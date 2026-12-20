import 'dart:io';
import 'dart:typed_data';

import 'package:audio_metadata_reader/audio_metadata_reader.dart';
import 'package:file_picker/file_picker.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:just_audio/just_audio.dart';

void main() => runApp(const AurelApp());

const bg = Color(0xFF090A0E);
const panel = Color(0xFF191B22);
const gold = Color(0xFFE2C58D);
const muted = Color(0xFF969BA8);
const white = Color(0xFFF7F5F0);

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
  const Song(this.title, this.artist, this.colors, {this.path, this.artwork});
  final String title, artist;
  final List<Color> colors;
  final String? path;
  final Uint8List? artwork;
}

class AurelHome extends StatefulWidget {
  const AurelHome({super.key});
  @override
  State<AurelHome> createState() => _AurelHomeState();
}

class _AurelHomeState extends State<AurelHome> {
  final AudioPlayer player = AudioPlayer();
  final List<Song> songs = [];
  final Set<String> liked = {};
  AppTab tab = AppTab.home;
  Song current = const Song('', '', [Color(0xFF343746), Color(0xFF171923)]);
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
        String artist = 'Unknown artist';
        Uint8List? cover;
        try {
          final metadata = readMetadata(File(path), getImage: true);
          title = metadata.title?.trim().isNotEmpty == true ? metadata.title!.trim() : fallbackTitle;
          artist = metadata.artist?.trim().isNotEmpty == true ? metadata.artist!.trim() : 'Unknown artist';
          if (metadata.pictures.isNotEmpty) cover = metadata.pictures.first.bytes;
        } catch (_) {
          // Keep playable files even when their format has no readable tags.
        }
        added.add(Song(title, artist, const [Color(0xFF80684F), Color(0xFF292A38)], path: path, artwork: cover));
        if (mounted) setState(() => _importedCount++);
      }
      if (!mounted) return;
      setState(() => songs.insertAll(0, added));
      if (added.isNotEmpty) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('${added.length} tracks added to your library')),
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
          SnackBar(content: Text('Import failed: $e')),
        );
      }
    } finally {
      if (mounted) setState(() => _isPickingFiles = false);
    }
  }

  Future<void> playSong(Song song) async {
    if (song.path == null) {
      ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('This is sample artwork. Import a music file to play audio.')));
      return;
    }
    try { setState(() => current = song); await player.setFilePath(song.path!); await player.play(); }
    catch (e) { if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('Playback error: $e'))); }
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
      IconButton(onPressed: _isPickingFiles ? null : importSongs, tooltip: 'Import music', icon: _isPickingFiles ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(strokeWidth: 2)) : const Icon(Icons.add_circle_outline, color: gold)),
      const CircleAvatar(radius: 17, backgroundColor: panel, child: Icon(Icons.person_outline, color: gold, size: 19)),
    ]),
  );

  Widget homePage() => CustomScrollView(slivers: [
    SliverToBoxAdapter(child: header()),
    SliverPadding(padding: const EdgeInsets.fromLTRB(22, 10, 22, 10), sliver: SliverToBoxAdapter(child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
      const Text('GOOD EVENING', style: TextStyle(color: gold, fontSize: 10, fontWeight: FontWeight.w800, letterSpacing: 2.3)),
      const SizedBox(height: 8),
      const Text('Feel every\nfrequency.', style: TextStyle(color: white, fontSize: 35, height: 1.04, fontWeight: FontWeight.w900, letterSpacing: -1)),
      const SizedBox(height: 8),
      const Text('A soundtrack for every side of you.', style: TextStyle(color: muted, fontSize: 13)),
      const SizedBox(height: 22),
      heroCard(),
      const SizedBox(height: 28),
      sectionTitle('Made for your mood'),
      const SizedBox(height: 13),
      SizedBox(height: 148, child: ListView(scrollDirection: Axis.horizontal, children: const [
        MoodCard('Deep Focus', 'Stay in the zone', [Color(0xFF315B65), Color(0xFF182C3B)], Icons.blur_on),
        MoodCard('After Hours', 'Own the night', [Color(0xFF765078), Color(0xFF2B203A)], Icons.nightlight_round),
        MoodCard('Golden Days', 'A brighter mood', [Color(0xFFB27A42), Color(0xFF573B32)], Icons.wb_sunny_outlined),
      ])),
      const SizedBox(height: 27),
      sectionTitle('Your music'),
      const SizedBox(height: 8),
      if (songs.isEmpty) const Padding(padding: EdgeInsets.symmetric(vertical: 18), child: Text('Your library is empty. Import music to get started.', style: TextStyle(color: muted))),
    ]))),
    SliverPadding(padding: const EdgeInsets.fromLTRB(13, 0, 13, 24), sliver: SliverList(delegate: SliverChildBuilderDelegate((c, i) => songRow(songs[i]), childCount: songs.length))),
  ]);

  Widget heroCard() => Container(
    height: 205, width: double.infinity,
    decoration: BoxDecoration(borderRadius: BorderRadius.circular(24), gradient: const LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: [Color(0xFF4C4550), Color(0xFF282A38), Color(0xFF171A24)]), border: Border.all(color: Colors.white10)),
    child: Stack(children: [
      Positioned(right: -20, top: -24, child: Icon(Icons.album_rounded, size: 205, color: Colors.white.withValues(alpha: .06))),
      Padding(padding: const EdgeInsets.all(21), child: Column(crossAxisAlignment: CrossAxisAlignment.start, mainAxisAlignment: MainAxisAlignment.end, children: [
        const Text('THE AUREL MIX', style: TextStyle(color: gold, fontSize: 10, letterSpacing: 2, fontWeight: FontWeight.w800)),
        const SizedBox(height: 8),
        const Text('A soundtrack\nfor right now.', style: TextStyle(color: white, fontSize: 25, height: 1.08, fontWeight: FontWeight.w800)),
        const SizedBox(height: 14),
        FilledButton.icon(onPressed: _isPickingFiles ? null : importSongs, style: FilledButton.styleFrom(backgroundColor: gold, foregroundColor: bg), icon: const Icon(Icons.add, size: 18), label: const Text('Add your music')),
      ])),
    ]),
  );

  Widget sectionTitle(String text) => Text(text, style: const TextStyle(color: white, fontSize: 19, fontWeight: FontWeight.w800, letterSpacing: -.3));

  Widget searchPage() => Column(children: [
    header(),
    const Padding(padding: EdgeInsets.fromLTRB(22, 8, 22, 16), child: Align(alignment: Alignment.centerLeft, child: Text('Search', style: TextStyle(color: white, fontSize: 30, fontWeight: FontWeight.w900)))),
    Padding(padding: const EdgeInsets.symmetric(horizontal: 20), child: TextField(onChanged: (v) => setState(() => query = v), decoration: InputDecoration(hintText: 'Songs, artists, albums', prefixIcon: const Icon(Icons.search, color: gold), filled: true, fillColor: panel, border: OutlineInputBorder(borderRadius: BorderRadius.circular(15), borderSide: BorderSide.none)))),
    const SizedBox(height: 12),
    Expanded(child: ListView(children: songs.where((s) => '${s.title} ${s.artist}'.toLowerCase().contains(query.toLowerCase())).map(songRow).toList())),
  ]);

  Widget libraryPage() {
    final favourites = songs.where((s) => liked.contains(s.title)).toList();
    final local = songs.where((s) => s.path != null).toList();
    return Column(children: [
      header(),
      const Padding(padding: EdgeInsets.fromLTRB(22, 8, 22, 18), child: Align(alignment: Alignment.centerLeft, child: Text('Your Library', style: TextStyle(color: white, fontSize: 30, fontWeight: FontWeight.w900)))),
      Padding(padding: const EdgeInsets.symmetric(horizontal: 20), child: Row(children: [
        Expanded(child: libraryCard('Liked songs', '${favourites.length} tracks', Icons.favorite, [Color(0xFF9B5A7E), Color(0xFF3A2748)])),
        const SizedBox(width: 10),
        Expanded(child: libraryCard('On this device', '${local.length} tracks', Icons.folder, [Color(0xFF4B7180), Color(0xFF203744)])),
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
      TextButton.icon(onPressed: _isPickingFiles ? null : importSongs, icon: const Icon(Icons.add, color: gold), label: const Text('Import music', style: TextStyle(color: gold))),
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
      song: current, player: player, queue: songs, onSongChanged: (song) => setState(() => current = song),
      isLiked: liked.contains(current.title), onLike: () => toggleLike(current),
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
      navItem(Icons.home_rounded, 'Home', AppTab.home),
      navItem(Icons.search_rounded, 'Search', AppTab.search),
      navItem(Icons.library_music_rounded, 'Your Library', AppTab.library),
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
  const AurelFullPlayer({super.key, required this.song, required this.player, required this.queue, required this.onSongChanged, required this.isLiked, required this.onLike});
  final Song song;
  final AudioPlayer player;
  final List<Song> queue;
  final ValueChanged<Song> onSongChanged;
  final bool isLiked;
  final VoidCallback onLike;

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
    appBar: AppBar(backgroundColor: bg, leading: IconButton(icon: const Icon(Icons.keyboard_arrow_down_rounded, color: white, size: 30), onPressed: () => Navigator.pop(context)), title: const Text('NOW PLAYING', style: TextStyle(color: muted, fontSize: 11, letterSpacing: 2)), centerTitle: true),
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
      const SizedBox(height: 16),
      Row(mainAxisAlignment: MainAxisAlignment.spaceEvenly, children: [
        IconButton(onPressed: () { final i = widget.queue.indexOf(song); if (i > 0) select(widget.queue[i - 1]); }, icon: const Icon(Icons.skip_previous_rounded, color: white, size: 38)),
        StreamBuilder<PlayerState>(stream: widget.player.playerStateStream, builder: (context, snap) {
          final isPlaying = snap.data?.playing ?? false;
          return IconButton(onPressed: () => isPlaying ? widget.player.pause() : widget.player.play(), icon: Icon(isPlaying ? Icons.pause_circle_filled_rounded : Icons.play_circle_fill_rounded, color: gold, size: 68));
        }),
        IconButton(onPressed: () { final i = widget.queue.indexOf(song); if (i >= 0 && i < widget.queue.length - 1) select(widget.queue[i + 1]); }, icon: const Icon(Icons.skip_next_rounded, color: white, size: 38)),
      ]),
      const Spacer(),
      Align(alignment: Alignment.centerLeft, child: TextButton.icon(onPressed: () => showModalBottomSheet(context: context, backgroundColor: panel, builder: (_) => SafeArea(child: ListView(shrinkWrap: true, children: widget.queue.map((item) => ListTile(leading: const Icon(Icons.music_note, color: gold), title: Text(item.title, style: const TextStyle(color: white)), subtitle: Text(item.artist, style: const TextStyle(color: muted)), onTap: () { Navigator.pop(context); select(item); })).toList()))), icon: const Icon(Icons.queue_music, color: gold), label: const Text('Queue', style: TextStyle(color: gold)))),
    ]))),
  );

  Widget _fallback() => Container(decoration: BoxDecoration(gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: song.colors)), child: const Center(child: Icon(Icons.graphic_eq_rounded, color: Colors.white70, size: 100)));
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
