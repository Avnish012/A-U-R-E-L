import 'dart:io';
import 'dart:convert';
import 'dart:typed_data';

import 'package:audio_metadata_reader/audio_metadata_reader.dart';
import 'package:file_picker/file_picker.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:just_audio/just_audio.dart';
import 'package:http/http.dart' as http;

void main() => runApp(const AurelApp());

const bg = Color(0xFF10191D);
const panel = Color(0xFF202B31);
const gold = Color(0xFF19B5D8);
const muted = Color(0xFF9AAAB2);
const white = Color(0xFFF2F7F8);

class AurelApp extends StatelessWidget {
  const AurelApp({super.key});
  @override
  Widget build(BuildContext context) => MaterialApp(
    title: 'AUREL',
    debugShowCheckedModeBanner: false,
    theme: ThemeData(useMaterial3: true, brightness: Brightness.dark, scaffoldBackgroundColor: bg, colorScheme: const ColorScheme.dark(primary: gold, surface: panel)),
    home: const AurelHome(),
  );
}

enum AppTab { home, search, library }

class Song {
  Song(this.title, this.artist, this.colors, {this.path, this.artwork});
  final String title, artist;
  final List<Color> colors;
  final String? path;
  final Uint8List? artwork;
  List<LyricLine>? lyrics;
}

class LyricLine {
  const LyricLine(this.time, this.text);
  final Duration? time;
  final String text;
  static List<LyricLine> parseLrc(String source) {
    final lines = <LyricLine>[];
    final stamp = RegExp(r'\[(\d{1,2}):(\d{2})(?:\.(\d{1,3}))?\]');
    for (final raw in const LineSplitter().convert(source)) {
      final matches = stamp.allMatches(raw).toList();
      final lyric = raw.replaceAll(stamp, '').trim();
      if (matches.isEmpty) { if (lyric.isNotEmpty) lines.add(LyricLine(null, lyric)); continue; }
      for (final match in matches) {
        final minutes = int.tryParse(match.group(1) ?? '') ?? 0;
        final seconds = int.tryParse(match.group(2) ?? '') ?? 0;
        final fraction = (match.group(3) ?? '').padRight(3, '0');
        lines.add(LyricLine(Duration(minutes: minutes, seconds: seconds, milliseconds: int.tryParse(fraction) ?? 0), lyric));
      }
    }
    lines.sort((a, b) => (a.time ?? Duration.zero).compareTo(b.time ?? Duration.zero));
    return lines;
  }
}

class AurelHome extends StatefulWidget {
  const AurelHome({super.key});
  @override
  State<AurelHome> createState() => _AurelHomeState();
}

class _AurelHomeState extends State<AurelHome> {
  final AndroidEqualizer equalizer = AndroidEqualizer();
  late final AudioPlayer player = AudioPlayer(audioPipeline: AudioPipeline(androidAudioEffects: [equalizer]));
  final List<Song> songs = [];
  final Set<String> liked = {};
  final List<Song> listeningHistory = [];
  List<Song> activeQueue = [];
  AppTab tab = AppTab.home;
  Song current = Song('', '', const [Color(0xFF343746), Color(0xFF171923)]);
  int _importTotal = 0;
  int _importedCount = 0;
  bool playing = false;
  bool _isPickingFiles = false;
  String query = '';

  @override
  void initState() {
    super.initState();
    player.playerStateStream.listen((s) { if (mounted) setState(() => playing = s.playing); });
  }
  @override
  void dispose() { player.dispose(); super.dispose(); }

  Future<void> importSongs() async {
    // Prevent a second native picker request while Android is still displaying one.
    if (_isPickingFiles || !mounted) return;
    setState(() => _isPickingFiles = true);
    try {
      final result = await FilePicker.platform.pickFiles(
        type: FileType.audio,
        allowMultiple: true,
      );
      if (result == null || !mounted) return;
      final files = result.files.where((f) => f.path != null).toList();
      setState(() { _importTotal = files.length; _importedCount = 0; });
      final added = <Song>[];
      for (final picked in files) {
        final path = picked.path!;
        final fallbackTitle = picked.name.contains('.')
            ? picked.name.substring(0, picked.name.lastIndexOf('.')) : picked.name;
        String title = fallbackTitle;
        String artist = 'Artiste inconnu';
        Uint8List? cover;
        List<LyricLine>? embeddedLyrics;
        try {
          final metadata = readMetadata(File(path), getImage: true);
          title = metadata.title?.trim().isNotEmpty == true ? metadata.title!.trim() : fallbackTitle;
          artist = metadata.artist?.trim().isNotEmpty == true ? metadata.artist!.trim() : 'Artiste inconnu';
          if (metadata.pictures.isNotEmpty) cover = metadata.pictures.first.bytes;
          final lyricText = metadata.lyrics?.trim();
          if (lyricText != null && lyricText.isNotEmpty) embeddedLyrics = LyricLine.parseLrc(lyricText);
        } catch (_) {
          // Keep playable files even when their format has no readable tags.
        }
        final importedSong = Song(title, artist, const [Color(0xFF80684F), Color(0xFF292A38)], path: path, artwork: cover);
        importedSong.lyrics = embeddedLyrics;
        added.add(importedSong);
        if (mounted) setState(() => _importedCount++);
      }
      if (!mounted) return;
      setState(() => songs.insertAll(0, added));
      if (added.isNotEmpty) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('${added.length} morceaux ajoutés à votre bibliothèque')),
        );
      }
    } on PlatformException catch (e) {
      if (!mounted) return;
      final message = e.code == 'already_active'
          ? 'The file picker is already open. Finish or close the current selection first.'
          : 'Import failed: ${e.message ?? e.code}';
      ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text(message)));
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Échec de l’importation : $e')),
        );
      }
    } finally {
      if (mounted) setState(() => _isPickingFiles = false);
    }
  }

  void _recordListen(Song song) {
    listeningHistory.removeWhere((item) => item.path == song.path);
    listeningHistory.insert(0, song);
    if (listeningHistory.length > 30) listeningHistory.removeRange(30, listeningHistory.length);
  }

  List<Song> get recommendations {
    if (songs.isEmpty) return [];
    final preferredArtists = <String, int>{};
    for (final song in songs.where((item) => liked.contains(item.title))) {
      final key = song.artist.toLowerCase();
      preferredArtists[key] = (preferredArtists[key] ?? 0) + 4;
    }
    for (final song in listeningHistory.take(8)) {
      final key = song.artist.toLowerCase();
      preferredArtists[key] = (preferredArtists[key] ?? 0) + 2;
    }
    final recentPaths = listeningHistory.take(4).map((song) => song.path).toSet();
    final ranked = songs.where((song) => song.path != null && !recentPaths.contains(song.path)).toList();
    ranked.sort((a, b) {
      final scoreA = preferredArtists[a.artist.toLowerCase()] ?? 0;
      final scoreB = preferredArtists[b.artist.toLowerCase()] ?? 0;
      return scoreB.compareTo(scoreA);
    });
    return ranked.take(12).toList();
  }

  Future<void> playRecommendationMix() async {
    final picks = recommendations;
    if (picks.isEmpty) {
      if (songs.isNotEmpty) {
        activeQueue = List<Song>.from(songs)..shuffle();
        await playSong(activeQueue.first, keepQueue: true);
      } else {
        await importSongs();
      }
      return;
    }
    activeQueue = List<Song>.from(picks)..shuffle();
    await playSong(activeQueue.first, keepQueue: true);
  }

  Future<void> playSong(Song song, {bool keepQueue = false}) async {
    if (song.path == null) {
      ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Importez un fichier audio pour commencer la lecture.')));
      return;
    }
    try { setState(() { current = song; _recordListen(song); if (!keepQueue) activeQueue = List<Song>.from(songs); }); await player.setFilePath(song.path!); await player.play(); }
    catch (e) { if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('Erreur de lecture : $e'))); }
  }

  void toggleLike(Song song) => setState(() { if (!liked.add(song.title)) liked.remove(song.title); });

  @override
  Widget build(BuildContext context) => Scaffold(
    body: SafeArea(child: Column(children: [
      Expanded(child: tab == AppTab.home ? homePage() : tab == AppTab.search ? searchPage() : libraryPage()),
      if (current.path != null) miniPlayer(),
      bottomNavigation(),
    ])),
  );

  Widget header() => Padding(
    padding: const EdgeInsets.fromLTRB(22, 17, 22, 12),
    child: Row(children: [
      Container(width: 37, height: 37, decoration: BoxDecoration(color: gold, borderRadius: BorderRadius.circular(12)), child: const Icon(Icons.graphic_eq_rounded, color: bg)),
      const SizedBox(width: 10),
      const Text('AUREL', style: TextStyle(color: white, fontWeight: FontWeight.w900, fontSize: 19, letterSpacing: 3)),
      const Spacer(),
      IconButton(onPressed: _isPickingFiles ? null : importSongs, tooltip: 'Importer de la musique', icon: _isPickingFiles ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(strokeWidth: 2)) : const Icon(Icons.add_circle_outline, color: gold)),
      const CircleAvatar(radius: 17, backgroundColor: panel, child: Icon(Icons.person_outline, color: gold, size: 19)),
    ]),
  );

  Widget homePage() => CustomScrollView(slivers: [
    SliverToBoxAdapter(child: header()),
    SliverPadding(padding: const EdgeInsets.fromLTRB(22, 10, 22, 10), sliver: SliverToBoxAdapter(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
      const Text('BONNE ÉCOUTE', style: TextStyle(color: gold, fontSize: 10, fontWeight: FontWeight.w800, letterSpacing: 2.3)),
      const SizedBox(height: 8),
      const Text('Ressentez chaque\nfréquence.', style: TextStyle(color: white, fontSize: 35, height: 1.04, fontWeight: FontWeight.w900, letterSpacing: -1)),
      const SizedBox(height: 8),
      const Text('Une bande-son pour chaque instant.', style: TextStyle(color: muted, fontSize: 13)),
      const SizedBox(height: 22),
      heroCard(),
      const SizedBox(height: 28),
      sectionTitle('Selon votre humeur'),
      const SizedBox(height: 13),
      SizedBox(height: 148, child: ListView(scrollDirection: Axis.horizontal, children: const [
        MoodCard('Concentration', 'Restez concentré', [Color(0xFF315B65), Color(0xFF182C3B)], Icons.blur_on),
        MoodCard('Après minuit', 'Vivez la nuit', [Color(0xFF765078), Color(0xFF2B203A)], Icons.nightlight_round),
        MoodCard('Jours dorés', 'Une humeur lumineuse', [Color(0xFFB27A42), Color(0xFF573B32)], Icons.wb_sunny_outlined),
      ])),
      const SizedBox(height: 27),
      Row(children: [
        Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          sectionTitle('Recommandé pour vous'),
          const SizedBox(height: 3),
          const Text('Un mix basé sur vos favoris et vos écoutes', style: TextStyle(color: muted, fontSize: 11)),
        ])),
        IconButton(onPressed: songs.isEmpty ? null : playRecommendationMix, tooltip: 'Lancer votre mix', icon: const Icon(Icons.shuffle_rounded, color: gold)),
      ]),
      const SizedBox(height: 8),
      if (recommendations.isNotEmpty)
        SizedBox(height: 160, child: ListView(scrollDirection: Axis.horizontal, children: recommendations.take(8).map((song) => GestureDetector(
          onTap: () { activeQueue = recommendations; playSong(song, keepQueue: true); },
          child: Container(width: 116, margin: const EdgeInsets.only(right: 12), child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            artwork(song, 112),
            const SizedBox(height: 7),
            Text(song.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: white, fontWeight: FontWeight.w700, fontSize: 12)),
            Text(song.artist, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: muted, fontSize: 10)),
          ])),
        )).toList())),
      if (recommendations.isEmpty && songs.isNotEmpty)
        const Padding(padding: EdgeInsets.symmetric(vertical: 8), child: Text('Écoutez quelques titres et ajoutez vos favoris pour personnaliser ce mix.', style: TextStyle(color: muted, fontSize: 12))),
      const SizedBox(height: 20),
      if (listeningHistory.isNotEmpty) ...[
        sectionTitle('Écoutés récemment'),
        const SizedBox(height: 8),
        ...listeningHistory.take(4).map(songRow),
        const SizedBox(height: 18),
      ],
      sectionTitle('Votre musique'),
      const SizedBox(height: 8),
      if (songs.isEmpty) const Padding(padding: EdgeInsets.symmetric(vertical: 18), child: Text('Votre bibliothèque est vide. Importez vos morceaux pour commencer.', style: TextStyle(color: muted))),
    ]))),
    SliverPadding(padding: const EdgeInsets.fromLTRB(13, 0, 13, 24), sliver: SliverList(delegate: SliverChildBuilderDelegate((c, i) => songRow(songs[i]), childCount: songs.length))),
  ]);

  Widget heroCard() => Container(
    height: 205, width: double.infinity,
    decoration: BoxDecoration(borderRadius: BorderRadius.circular(24), gradient: const LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: [Color(0xFF4C4550), Color(0xFF282A38), Color(0xFF171A24)]), border: Border.all(color: Colors.white10)),
    child: Stack(children: [
      Positioned(right: -20, top: -24, child: Icon(Icons.album_rounded, size: 205, color: Colors.white.withValues(alpha: .06))),
      Padding(padding: const EdgeInsets.all(21), child: Column(crossAxisAlignment: CrossAxisAlignment.start, mainAxisAlignment: MainAxisAlignment.end, children: [
        const Text('LE MIX AUREL', style: TextStyle(color: gold, fontSize: 10, letterSpacing: 2, fontWeight: FontWeight.w800)),
        const SizedBox(height: 8),
        const Text('La musique\npour maintenant.', style: TextStyle(color: white, fontSize: 25, height: 1.08, fontWeight: FontWeight.w800)),
        const SizedBox(height: 14),
        FilledButton.icon(onPressed: _isPickingFiles ? null : importSongs, style: FilledButton.styleFrom(backgroundColor: gold, foregroundColor: bg), icon: const Icon(Icons.add, size: 18), label: const Text('Ajouter ma musique')),
      ])),
    ]),
  );

  Widget sectionTitle(String text) => Text(text, style: const TextStyle(color: white, fontSize: 19, fontWeight: FontWeight.w800, letterSpacing: -.3));

  Widget searchPage() => Column(children: [
    header(),
    const Padding(padding: EdgeInsets.fromLTRB(22, 8, 22, 16), child: Align(alignment: Alignment.centerLeft, child: Text('Rechercher', style: TextStyle(color: white, fontSize: 30, fontWeight: FontWeight.w900)))),
    Padding(padding: const EdgeInsets.symmetric(horizontal: 20), child: TextField(onChanged: (v) => setState(() => query = v), decoration: InputDecoration(hintText: 'Titres, artistes, albums', prefixIcon: const Icon(Icons.search, color: gold), filled: true, fillColor: panel, border: OutlineInputBorder(borderRadius: BorderRadius.circular(15), borderSide: BorderSide.none)))),
    const SizedBox(height: 12),
    Expanded(child: ListView(children: songs.where((s) => '${s.title} ${s.artist}'.toLowerCase().contains(query.toLowerCase())).map(songRow).toList())),
  ]);

  Widget libraryPage() {
    final favourites = songs.where((s) => liked.contains(s.title)).toList();
    final local = songs.where((s) => s.path != null).toList();
    return Column(children: [
      header(),
      const Padding(padding: EdgeInsets.fromLTRB(22, 8, 22, 18), child: Align(alignment: Alignment.centerLeft, child: Text('Ma bibliothèque', style: TextStyle(color: white, fontSize: 30, fontWeight: FontWeight.w900)))),
      Padding(padding: const EdgeInsets.symmetric(horizontal: 20), child: Row(children: [
        Expanded(child: libraryCard('Titres favoris', '${favourites.length} tracks', Icons.favorite, [Color(0xFF9B5A7E), Color(0xFF3A2748)])),
        const SizedBox(width: 10),
        Expanded(child: libraryCard('Sur cet appareil', '${local.length} tracks', Icons.folder, [Color(0xFF4B7180), Color(0xFF203744)])),
      ])),
      const SizedBox(height: 14),
      Expanded(child: ListView(children: [
        if (_importTotal > 0) Padding(padding: const EdgeInsets.fromLTRB(20, 4, 20, 12), child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          Text('Adding music  •  $_importedCount / $_importTotal', style: const TextStyle(color: white, fontSize: 12)),
          const SizedBox(height: 7), LinearProgressIndicator(value: _importTotal == 0 ? 0 : _importedCount / _importTotal, color: gold, backgroundColor: panel),
        ])),
        if (local.isEmpty) const Padding(padding: EdgeInsets.all(24), child: Text('No music imported yet. Add songs from your device.', textAlign: TextAlign.center, style: TextStyle(color: muted))),
        ...local.map(songRow),
      ])),
      TextButton.icon(onPressed: _isPickingFiles ? null : importSongs, icon: const Icon(Icons.add, color: gold), label: const Text('Importer de la musique', style: TextStyle(color: gold))),
    ]);
  }

  Widget libraryCard(String title, String sub, IconData icon, List<Color> colors) => Container(
    height: 112, padding: const EdgeInsets.all(13), decoration: BoxDecoration(gradient: LinearGradient(colors: colors), borderRadius: BorderRadius.circular(17)),
    child: Column(crossAxisAlignment: CrossAxisAlignment.start, mainAxisAlignment: MainAxisAlignment.spaceBetween, children: [
      Icon(icon, color: Colors.white, size: 22),
      Column(crossAxisAlignment: CrossAxisAlignment.start, children: [Text(title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: Colors.white, fontWeight: FontWeight.w800)), Text(sub, style: const TextStyle(color: Colors.white70, fontSize: 11))]),
    ]),
  );

  Widget songRow(Song song) => ListTile(
    onTap: () => playSong(song), contentPadding: const EdgeInsets.symmetric(horizontal: 9, vertical: 1),
    leading: artwork(song, 49),
    title: Text(song.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: white, fontWeight: FontWeight.w600, fontSize: 14)),
    subtitle: Text(song.artist, style: const TextStyle(color: muted, fontSize: 12)),
    trailing: IconButton(onPressed: () => toggleLike(song), icon: Icon(liked.contains(song.title) ? Icons.favorite : Icons.favorite_border, color: liked.contains(song.title) ? gold : muted, size: 20)),
  );

  Widget artwork(Song song, double size) => ClipRRect(
    borderRadius: BorderRadius.circular(10),
    child: song.artwork != null
        ? Image.memory(song.artwork!, width: size, height: size, fit: BoxFit.cover, errorBuilder: (_, __, ___) => _fallbackArtwork(song, size))
        : _fallbackArtwork(song, size),
  );

  Widget _fallbackArtwork(Song song, double size) => Container(
    width: size, height: size,
    decoration: BoxDecoration(gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: song.colors)),
    child: Icon(Icons.graphic_eq_rounded, color: Colors.white70, size: size * .45),
  );

  Widget miniPlayer() => GestureDetector(
    onTap: () => Navigator.of(context).push(MaterialPageRoute(builder: (_) => AurelFullPlayer(
      song: current, player: player, queue: activeQueue.isEmpty ? songs : activeQueue, onSongChanged: (song) => setState(() { current = song; _recordListen(song); }),
      isLiked: liked.contains(current.title), onLike: () => toggleLike(current), equalizer: equalizer,
    ))),
    child: Container(
      margin: const EdgeInsets.fromLTRB(12, 5, 12, 8), padding: const EdgeInsets.fromLTRB(9, 5, 5, 3),
      decoration: BoxDecoration(color: const Color(0xFF292B32), borderRadius: BorderRadius.circular(13), border: Border.all(color: Colors.white10)),
      child: Column(mainAxisSize: MainAxisSize.min, children: [
        Row(children: [
          artwork(current, 42), const SizedBox(width: 10),
          Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [Text(current.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: white, fontWeight: FontWeight.w700, fontSize: 12)), Text(current.artist, style: const TextStyle(color: muted, fontSize: 10))])),
          IconButton(onPressed: () { if (player.playing) { player.pause(); } else { player.play(); } }, icon: Icon(playing ? Icons.pause_rounded : Icons.play_arrow_rounded, color: white)),
        ]),
        StreamBuilder<Duration>(
          stream: player.positionStream,
          builder: (context, snapshot) {
            final total = player.duration ?? Duration.zero;
            final position = snapshot.data ?? Duration.zero;
            final value = total.inMilliseconds <= 0 ? 0.0 : (position.inMilliseconds / total.inMilliseconds).clamp(0.0, 1.0).toDouble();
            return LinearProgressIndicator(value: value, minHeight: 2, color: gold, backgroundColor: Colors.white12);
          },
        ),
      ]),
    ),
  );

  Widget bottomNavigation() => Container(
    decoration: const BoxDecoration(color: bg, border: Border(top: BorderSide(color: Color(0xFF22252D)))),
    padding: const EdgeInsets.only(top: 7, bottom: 5),
    child: Row(mainAxisAlignment: MainAxisAlignment.spaceAround, children: [
      navItem(Icons.home_rounded, 'Accueil', AppTab.home),
      navItem(Icons.search_rounded, 'Rechercher', AppTab.search),
      navItem(Icons.library_music_rounded, 'Ma bibliothèque', AppTab.library),
    ]),
  );

  Widget navItem(IconData icon, String label, AppTab target) {
    final active = tab == target;
    return InkWell(onTap: () => setState(() => tab = target), child: Padding(padding: const EdgeInsets.symmetric(horizontal: 17, vertical: 5), child: Column(mainAxisSize: MainAxisSize.min, children: [
      Icon(icon, color: active ? gold : muted, size: 22), const SizedBox(height: 3),
      Text(label, style: TextStyle(color: active ? gold : muted, fontSize: 10, fontWeight: active ? FontWeight.w700 : FontWeight.w400)),
    ])));
  }
}


class AurelFullPlayer extends StatefulWidget {
  const AurelFullPlayer({super.key, required this.song, required this.player, required this.queue, required this.onSongChanged, required this.isLiked, required this.onLike, required this.equalizer});
  final Song song;
  final AudioPlayer player;
  final List<Song> queue;
  final ValueChanged<Song> onSongChanged;
  final bool isLiked;
  final VoidCallback onLike;
  final AndroidEqualizer equalizer;

  @override
  State<AurelFullPlayer> createState() => _AurelFullPlayerState();
}

class _AurelFullPlayerState extends State<AurelFullPlayer> {
  late Song song = widget.song;

  Future<void> select(Song next) async {
    if (next.path == null) return;
    setState(() => song = next);
    widget.onSongChanged(next);
    await widget.player.setFilePath(next.path!);
    await widget.player.play();
  }

  String time(Duration value) {
    final minutes = value.inMinutes.remainder(60).toString().padLeft(2, '0');
    final seconds = value.inSeconds.remainder(60).toString().padLeft(2, '0');
    return '${value.inHours > 0 ? '${value.inHours}:' : ''}$minutes:$seconds';
  }

  @override
  Widget build(BuildContext context) => Scaffold(
    backgroundColor: bg,
    appBar: AppBar(backgroundColor: bg, leading: IconButton(icon: const Icon(Icons.keyboard_arrow_down_rounded, color: white, size: 30), onPressed: () => Navigator.pop(context)), title: const Text('EN COURS DE LECTURE', style: TextStyle(color: muted, fontSize: 11, letterSpacing: 2)), centerTitle: true),
    body: SafeArea(child: Padding(padding: const EdgeInsets.fromLTRB(26, 12, 26, 24), child: Column(children: [
      const Spacer(),
      AspectRatio(aspectRatio: 1, child: Container(
        decoration: BoxDecoration(borderRadius: BorderRadius.circular(26), boxShadow: [BoxShadow(color: gold.withValues(alpha: .12), blurRadius: 40, spreadRadius: 2)]),
        child: ClipRRect(borderRadius: BorderRadius.circular(26), child: song.artwork != null
          ? Image.memory(song.artwork!, fit: BoxFit.cover, errorBuilder: (_, __, ___) => _fallback())
          : _fallback()),
      )),
      const Spacer(),
      Row(children: [
        Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          Text(song.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: white, fontSize: 22, fontWeight: FontWeight.w800)),
          const SizedBox(height: 5), Text(song.artist, style: const TextStyle(color: muted, fontSize: 14)),
        ])),
        IconButton(onPressed: widget.onLike, icon: Icon(widget.isLiked ? Icons.favorite : Icons.favorite_border, color: gold, size: 27)),
      ]),
      const SizedBox(height: 22),
      StreamBuilder<Duration>(stream: widget.player.positionStream, builder: (context, snapshot) {
        final duration = widget.player.duration ?? Duration.zero;
        final position = snapshot.data ?? Duration.zero;
        final max = duration.inMilliseconds.toDouble().clamp(1.0, double.infinity).toDouble();
        return Column(children: [
          Slider(value: position.inMilliseconds.toDouble().clamp(0.0, max).toDouble(), max: max, onChanged: duration == Duration.zero ? null : (v) => widget.player.seek(Duration(milliseconds: v.round())), activeColor: gold, inactiveColor: panel),
          Row(mainAxisAlignment: MainAxisAlignment.spaceBetween, children: [Text(time(position), style: const TextStyle(color: muted, fontSize: 11)), Text(time(duration), style: const TextStyle(color: muted, fontSize: 11))]),
        ]);
      }),
      const SizedBox(height: 10),
      Align(alignment: Alignment.centerRight, child: TextButton.icon(
        onPressed: () => Navigator.of(context).push(MaterialPageRoute(builder: (_) => AurelLyricsPage(song: song, player: widget.player))),
        icon: const Icon(Icons.lyrics_outlined, color: white, size: 18),
        label: const Text('Paroles', style: TextStyle(color: white, fontWeight: FontWeight.w700)),
        style: TextButton.styleFrom(backgroundColor: Colors.white.withValues(alpha: .07), shape: const StadiumBorder(), padding: const EdgeInsets.symmetric(horizontal: 15, vertical: 9)),
      )),
      const SizedBox(height: 8),
      Row(mainAxisAlignment: MainAxisAlignment.center, children: [
        TextButton.icon(onPressed: () => Navigator.of(context).push(MaterialPageRoute(builder: (_) => AurelLyricsPage(song: song, player: widget.player))), icon: const Icon(Icons.lyrics_outlined, color: white), label: const Text('Paroles', style: TextStyle(color: white))),
        const SizedBox(width: 12),
        TextButton.icon(onPressed: () => showModalBottomSheet(context: context, isScrollControlled: true, backgroundColor: panel, builder: (_) => AurelEqualizerSheet(equalizer: widget.equalizer)), icon: const Icon(Icons.equalizer_rounded, color: gold), label: const Text('Égaliseur', style: TextStyle(color: gold))),
      ]),
      const SizedBox(height: 8),
      Row(mainAxisAlignment: MainAxisAlignment.spaceEvenly, children: [
        IconButton(onPressed: () { final i = widget.queue.indexOf(song); if (i > 0) select(widget.queue[i - 1]); }, icon: const Icon(Icons.skip_previous_rounded, color: white, size: 38)),
        StreamBuilder<PlayerState>(stream: widget.player.playerStateStream, builder: (context, snap) {
          final isPlaying = snap.data?.playing ?? false;
          return IconButton(onPressed: () => isPlaying ? widget.player.pause() : widget.player.play(), icon: Icon(isPlaying ? Icons.pause_circle_filled_rounded : Icons.play_circle_fill_rounded, color: gold, size: 68));
        }),
        IconButton(onPressed: () { final i = widget.queue.indexOf(song); if (i >= 0 && i < widget.queue.length - 1) select(widget.queue[i + 1]); }, icon: const Icon(Icons.skip_next_rounded, color: white, size: 38)),
      ]),
      const Spacer(),
      Align(alignment: Alignment.centerLeft, child: TextButton.icon(onPressed: () => showModalBottomSheet(context: context, backgroundColor: panel, builder: (_) => SafeArea(child: ListView(shrinkWrap: true, children: widget.queue.map((item) => ListTile(leading: const Icon(Icons.music_note, color: gold), title: Text(item.title, style: const TextStyle(color: white)), subtitle: Text(item.artist, style: const TextStyle(color: muted)), onTap: () { Navigator.pop(context); select(item); })).toList()))), icon: const Icon(Icons.queue_music, color: gold), label: const Text('File d’attente', style: TextStyle(color: gold)))),
    ]))),
  );

  Widget _fallback() => Container(decoration: BoxDecoration(gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: song.colors)), child: const Center(child: Icon(Icons.graphic_eq_rounded, color: Colors.white70, size: 100)));
}


class AurelLyricsPage extends StatefulWidget {
  const AurelLyricsPage({super.key, required this.song, required this.player});
  final Song song;
  final AudioPlayer player;
  @override
  State<AurelLyricsPage> createState() => _AurelLyricsPageState();
}

class _AurelLyricsPageState extends State<AurelLyricsPage> {
  final ScrollController _scroll = ScrollController();
  List<LyricLine> _lines = [];
  bool _loading = false;
  bool _onlineAttempted = false;
  String? _message;
  int _active = -1;

  @override
  void initState() {
    super.initState();
    _lines = widget.song.lyrics ?? [];
    if (_lines.isEmpty) _loadOnline();
    widget.player.positionStream.listen((_) { if (mounted) _syncActiveLine(); });
  }
  @override
  void dispose() { _scroll.dispose(); super.dispose(); }

  int _indexAt(Duration position) {
    var index = -1;
    for (var i = 0; i < _lines.length; i++) {
      final at = _lines[i].time;
      if (at == null) continue;
      if (at <= position) index = i; else break;
    }
    return index;
  }

  void _syncActiveLine() {
    final next = _indexAt(widget.player.position);
    if (next == _active || next < 0) return;
    setState(() => _active = next);
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (!_scroll.hasClients) return;
      final target = (next * 76.0 - 150).clamp(0.0, _scroll.position.maxScrollExtent);
      _scroll.animateTo(target, duration: const Duration(milliseconds: 550), curve: Curves.easeOutCubic);
    });
  }

  Future<void> _loadOnline() async {
    if (_loading || _onlineAttempted) return;
    if (widget.song.title.trim().isEmpty || widget.song.artist.trim().isEmpty) {
      setState(() => _message = 'Track title and artist are needed to search online.');
      return;
    }
    setState(() { _loading = true; _message = null; });
    _onlineAttempted = true;
    try {
      final duration = widget.player.duration?.inSeconds;
      final uri = Uri.https('lrclib.net', '/api/get', {
        'track_name': widget.song.title,
        'artist_name': widget.song.artist,
        if (duration != null && duration > 0) 'duration': '$duration',
      });
      final response = await http.get(uri, headers: {
        'User-Agent': 'AUREL/0.1.0 (https://github.com/Avnish012/A-U-R-E-L)',
      }).timeout(const Duration(seconds: 12));
      if (response.statusCode == 200) {
        final data = jsonDecode(response.body) as Map<String, dynamic>;
        final synced = data['syncedLyrics'] as String?;
        final plain = data['plainLyrics'] as String?;
        final found = synced != null && synced.trim().isNotEmpty
            ? LyricLine.parseLrc(synced)
            : (plain ?? '').split('\n').where((line) => line.trim().isNotEmpty).map((line) => LyricLine(null, line.trim())).toList();
        if (found.isNotEmpty && mounted) {
          setState(() { _lines = found; _active = found.any((line) => line.time != null) ? -1 : 0; _message = null; });
          widget.song.lyrics = found;
          _syncActiveLine();
        } else if (mounted) {
          setState(() => _message = 'Aucune parole disponible pour ce morceau.');
        }
      } else if (mounted) {
        setState(() => _message = response.statusCode == 404
            ? 'Aucune parole trouvée en ligne. Vous pouvez charger un fichier .lrc.'
            : 'Lyrics service is temporarily unavailable (' + response.statusCode.toString() + ').');
      }
    } catch (_) {
      if (mounted) setState(() => _message = 'Could not reach the lyrics service. Check your internet connection or load an .lrc file.');
    } finally {
      if (mounted) setState(() => _loading = false);
    }
  }

  Future<void> _loadLocalLrc() async {
    try {
      final result = await FilePicker.platform.pickFiles(type: FileType.custom, allowedExtensions: ['lrc', 'txt']);
      if (result == null || result.files.single.path == null) return;
      final content = await File(result.files.single.path!).readAsString();
      final parsed = LyricLine.parseLrc(content);
      if (parsed.isEmpty) {
        setState(() => _message = 'This file contains no readable LRC timestamps or lyrics.');
        return;
      }
      setState(() { _lines = parsed; _active = parsed.any((line) => line.time != null) ? -1 : 0; _message = null; });
      widget.song.lyrics = parsed;
      _syncActiveLine();
    } catch (error) {
      if (mounted) setState(() => _message = 'Could not open this lyrics file: $error');
    }
  }

  @override
  Widget build(BuildContext context) => Scaffold(
    backgroundColor: bg,
    appBar: AppBar(
      backgroundColor: bg,
      leading: IconButton(onPressed: () => Navigator.pop(context), icon: const Icon(Icons.arrow_back_rounded, color: white)),
      title: const Text('PAROLES', style: TextStyle(color: muted, fontSize: 11, letterSpacing: 2.4, fontWeight: FontWeight.w800)),
      centerTitle: true,
      actions: [IconButton(onPressed: _loadLocalLrc, tooltip: 'Charger un fichier .lrc', icon: const Icon(Icons.folder_open_rounded, color: gold))],
    ),
    body: SafeArea(child: Column(children: [
      Padding(
        padding: const EdgeInsets.fromLTRB(24, 12, 24, 16),
        child: Row(children: [
          Container(width: 48, height: 48, decoration: BoxDecoration(color: panel, borderRadius: BorderRadius.circular(12)), child: const Icon(Icons.graphic_eq_rounded, color: gold, size: 25)),
          const SizedBox(width: 13),
          Expanded(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(widget.song.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: white, fontSize: 16, fontWeight: FontWeight.w800)),
            const SizedBox(height: 4),
            Text(widget.song.artist, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: muted, fontSize: 12)),
          ])),
          if (_loading) const SizedBox(width: 19, height: 19, child: CircularProgressIndicator(strokeWidth: 2, color: gold)),
        ]),
      ),
      const Divider(color: Colors.white10, height: 1),
      Expanded(child: _lines.isEmpty
        ? Center(child: Padding(padding: const EdgeInsets.all(28), child: Column(mainAxisSize: MainAxisSize.min, children: [
            Icon(_loading ? Icons.graphic_eq_rounded : Icons.lyrics_outlined, color: gold, size: 38),
            const SizedBox(height: 14),
            Text(_loading ? 'Recherche de vos paroles…' : (_message ?? 'Aucune parole chargée pour le moment.'), textAlign: TextAlign.center, style: const TextStyle(color: white, fontSize: 14, height: 1.5)),
            const SizedBox(height: 18),
            OutlinedButton.icon(onPressed: _loadLocalLrc, icon: const Icon(Icons.folder_open_rounded), label: const Text('Ouvrir un fichier .LRC')),
            if (!_loading) TextButton(onPressed: _loadOnline, child: const Text('Réessayer la recherche en ligne', style: TextStyle(color: gold))),
          ])))
        : ListView.builder(
            controller: _scroll,
            padding: const EdgeInsets.fromLTRB(25, 70, 25, 110),
            itemCount: _lines.length,
            itemBuilder: (context, index) {
              final line = _lines[index];
              final active = index == _active;
              final timed = line.time != null;
              return GestureDetector(
                onTap: timed ? () => widget.player.seek(line.time!) : null,
                child: AnimatedContainer(
                  duration: const Duration(milliseconds: 280),
                  curve: Curves.easeOutCubic,
                  margin: const EdgeInsets.only(bottom: 18),
                  padding: const EdgeInsets.symmetric(vertical: 3),
                  child: AnimatedDefaultTextStyle(
                    duration: const Duration(milliseconds: 280),
                    curve: Curves.easeOutCubic,
                    style: TextStyle(
                      color: active ? Colors.white : Colors.white.withValues(alpha: .34),
                      fontSize: active ? 25 : 21,
                      height: 1.28,
                      fontWeight: active ? FontWeight.w900 : FontWeight.w700,
                      shadows: active ? [Shadow(color: Colors.white.withValues(alpha: .72), blurRadius: 19), Shadow(color: Colors.white.withValues(alpha: .28), blurRadius: 32)] : [],
                    ),
                    child: Text(line.text),
                  ),
                ),
              );
            },
          )),
      Container(
        padding: const EdgeInsets.fromLTRB(20, 9, 20, 14),
        decoration: const BoxDecoration(border: Border(top: BorderSide(color: Colors.white10))),
        child: Row(children: [
          const Icon(Icons.auto_awesome, color: gold, size: 15),
          const SizedBox(width: 8),
          Expanded(child: Text(_lines.any((line) => line.time != null) ? 'PAROLES SYNCHRONISÉES  •  TOUCHEZ UNE LIGNE POUR AVANCER' : 'PAROLES', style: const TextStyle(color: muted, fontSize: 9, letterSpacing: 1.4, fontWeight: FontWeight.w800))),
          TextButton(onPressed: _loadLocalLrc, child: const Text('FICHIER .LRC', style: TextStyle(color: gold, fontSize: 10, letterSpacing: 1))),
        ]),
      ),
    ])),
  );
}


class AurelEqualizerSheet extends StatefulWidget {
  const AurelEqualizerSheet({super.key, required this.equalizer});
  final AndroidEqualizer equalizer;
  @override
  State<AurelEqualizerSheet> createState() => _AurelEqualizerSheetState();
}
class _AurelEqualizerSheetState extends State<AurelEqualizerSheet> {
  AndroidEqualizerParameters? parameters;
  bool enabled = false;
  String preset = 'Personnalisé';
  @override
  void initState() { super.initState(); _load(); }
  Future<void> _load() async {
    try { final p = await widget.equalizer.parameters; if (!mounted) return; await widget.equalizer.setEnabled(true); setState(() { parameters = p; enabled = true; }); }
    catch (_) { if (mounted) setState(() => enabled = false); }
  }
  Future<void> _preset(String name, List<double> gains) async {
    final p = parameters; if (p == null) return;
    for (var i = 0; i < p.bands.length; i++) { await p.bands[i].setGain(gains[i.clamp(0, gains.length - 1)]); }
    if (mounted) setState(() => preset = name);
  }
  @override
  Widget build(BuildContext context) {
    final p = parameters;
    return SafeArea(child: Padding(padding: const EdgeInsets.fromLTRB(20, 18, 20, 24), child: p == null
      ? Column(mainAxisSize: MainAxisSize.min, children: [
          const Icon(Icons.equalizer_rounded, color: gold, size: 34),
          const SizedBox(height: 12),
          const Text('Égaliseur indisponible', style: TextStyle(color: white, fontSize: 18, fontWeight: FontWeight.bold)),
          const Text('L’égaliseur natif est disponible sur Android.', style: TextStyle(color: muted)),
          TextButton(onPressed: _load, child: const Text('Réessayer')),
        ])
      : Column(mainAxisSize: MainAxisSize.min, children: [
          Row(children: [const Expanded(child: Text('Égaliseur audio', style: TextStyle(color: white, fontSize: 20, fontWeight: FontWeight.bold))), Switch(value: enabled, activeColor: gold, onChanged: (v) async { await widget.equalizer.setEnabled(v); if (mounted) setState(() => enabled = v); })]),
          Align(alignment: Alignment.centerLeft, child: Text('PRÉRÉGLAGES', style: TextStyle(color: muted, fontSize: 10, letterSpacing: 1.5))),
          const SizedBox(height: 8),
          Wrap(spacing: 6, children: [
            ActionChip(label: const Text('Plat'), onPressed: () => _preset('Plat', List.filled(p.bands.length, 0))),
            ActionChip(label: const Text('Basses'), onPressed: () => _preset('Basses', List.generate(p.bands.length, (i) => i < 2 ? 5.0 : -1.0))),
            ActionChip(label: const Text('Voix'), onPressed: () => _preset('Voix', List.generate(p.bands.length, (i) => i >= 2 && i <= 4 ? 3.0 : -1.0))),
            ActionChip(label: const Text('Aigus'), onPressed: () => _preset('Aigus', List.generate(p.bands.length, (i) => i >= p.bands.length - 2 ? 5.0 : -1.0))),
          ]),
          const SizedBox(height: 12),
          SizedBox(height: 180, child: Row(children: p.bands.map((band) => Expanded(child: Column(children: [
            Expanded(child: RotatedBox(quarterTurns: 3, child: Slider(value: band.gain.clamp(p.minDecibels, p.maxDecibels).toDouble(), min: p.minDecibels, max: p.maxDecibels, activeColor: gold, onChanged: enabled ? (v) { band.setGain(v); setState(() => preset = 'Personnalisé'); } : null))),
            Text(band.centerFrequency >= 1000 ? '${(band.centerFrequency / 1000).toStringAsFixed(1)}k' : '${band.centerFrequency.round()}', style: const TextStyle(color: muted, fontSize: 9)),
          ]))).toList())),
          Text(preset, style: const TextStyle(color: gold, fontWeight: FontWeight.bold)),
        ])));
  }
}

class MoodCard extends StatelessWidget {
  const MoodCard(this.title, this.subtitle, this.colors, this.icon, {super.key});
  final String title, subtitle;
  final List<Color> colors;
  final IconData icon;
  @override
  Widget build(BuildContext context) => Container(width: 154, margin: const EdgeInsets.only(right: 11), padding: const EdgeInsets.all(14),
    decoration: BoxDecoration(gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: colors), borderRadius: BorderRadius.circular(17)),
    child: Column(crossAxisAlignment: CrossAxisAlignment.start, mainAxisAlignment: MainAxisAlignment.spaceBetween, children: [
      Icon(icon, color: Colors.white, size: 25),
      Column(crossAxisAlignment: CrossAxisAlignment.start, children: [Text(title, style: const TextStyle(color: Colors.white, fontWeight: FontWeight.w800)), Text(subtitle, style: const TextStyle(color: Colors.white70, fontSize: 10))]),
    ]),
  );
}
