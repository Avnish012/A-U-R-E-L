import 'package:file_picker/file_picker.dart';
import 'package:flutter/material.dart';
import 'package:just_audio/just_audio.dart';

void main() {
  runApp(const AurelApp());
}

const _ink = Color(0xFF0B0C0F);
const _panel = Color(0xFF15171C);
const _panelSoft = Color(0xFF1D2027);
const _gold = Color(0xFFD9BD83);
const _muted = Color(0xFF9297A3);

class AurelApp extends StatelessWidget {
  const AurelApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'AUREL',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        useMaterial3: true,
        brightness: Brightness.dark,
        scaffoldBackgroundColor: _ink,
        colorScheme: const ColorScheme.dark(
          primary: _gold,
          secondary: _gold,
          surface: _panel,
          onSurface: Color(0xFFF5F1E8),
        ),
        fontFamily: 'Roboto',
        textTheme: const TextTheme(
          headlineLarge: TextStyle(
            color: Color(0xFFF5F1E8),
            fontWeight: FontWeight.w700,
            letterSpacing: -1.2,
          ),
          headlineMedium: TextStyle(
            color: Color(0xFFF5F1E8),
            fontWeight: FontWeight.w700,
            letterSpacing: -0.6,
          ),
          titleLarge: TextStyle(
            color: Color(0xFFF5F1E8),
            fontWeight: FontWeight.w600,
          ),
          bodyMedium: TextStyle(color: Color(0xFFB9BDC6)),
        ),
      ),
      home: const AurelShell(),
    );
  }
}

enum AurelPage { home, search, library }

class Track {
  const Track({
    required this.title,
    required this.artist,
    required this.album,
    required this.duration,
    required this.colors,
    this.path,
  });

  final String title;
  final String artist;
  final String album;
  final String duration;
  final List<Color> colors;
  final String? path;
}

const demoTracks = <Track>[
  Track(
    title: 'Midnight in Motion',
    artist: 'AUREL Sessions',
    album: 'After Hours',
    duration: '3:42',
    colors: [Color(0xFF80684F), Color(0xFF292A38)],
  ),
  Track(
    title: 'Golden Hour',
    artist: 'The Quiet Ones',
    album: 'Soft Focus',
    duration: '4:08',
    colors: [Color(0xFFB58A55), Color(0xFF493D38)],
  ),
  Track(
    title: 'Blue Horizon',
    artist: 'Northbound',
    album: 'Open Skies',
    duration: '3:56',
    colors: [Color(0xFF47718A), Color(0xFF202B40)],
  ),
  Track(
    title: 'Velvet Echoes',
    artist: 'Mira Sol',
    album: 'Velvet Echoes',
    duration: '3:31',
    colors: [Color(0xFF795B78), Color(0xFF292334)],
  ),
];

class AurelShell extends StatefulWidget {
  const AurelShell({super.key});

  @override
  State<AurelShell> createState() => _AurelShellState();
}

class _AurelShellState extends State<AurelShell> {
  AurelPage _page = AurelPage.home;
  Track _currentTrack = demoTracks.first;
  bool _isPlaying = false;
  final AudioPlayer _audioPlayer = AudioPlayer();
  final List<Track> _tracks = List<Track>.from(demoTracks);
  final Set<String> _favourites = {};

  @override
  void initState() {
    super.initState();
    _audioPlayer.playerStateStream.listen((state) {
      if (mounted) setState(() => _isPlaying = state.playing);
    });
  }

  @override
  void dispose() {
    _audioPlayer.dispose();
    super.dispose();
  }

  Future<void> _importAudio() async {
    try {
      final result = await FilePicker.platform.pickFiles(
        type: FileType.audio,
        allowMultiple: true,
      );
      if (result == null) return;

      final imported = result.files
          .where((file) => file.path != null)
          .map((file) {
        final name = file.name.contains('.')
            ? file.name.substring(0, file.name.lastIndexOf('.'))
            : file.name;
        return Track(
          title: name,
          artist: 'Local audio',
          album: 'On this device',
          duration: '--:--',
          path: file.path,
          colors: const [Color(0xFF80684F), Color(0xFF292A38)],
        );
      }).toList();

      if (!mounted) return;
      setState(() => _tracks.insertAll(0, imported));
      if (imported.isNotEmpty) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('${imported.length} audio file(s) added to your library.')),
        );
      }
    } catch (error) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Could not import audio: $error')),
        );
      }
    }
  }

  Future<void> _playTrack(Track track) async {
    if (track.path == null) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('This is a demo track. Import an audio file to play real music.'),
        ),
      );
      return;
    }
    try {
      setState(() => _currentTrack = track);
      await _audioPlayer.setFilePath(track.path!);
      await _audioPlayer.play();
    } catch (error) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Playback error: $error')),
        );
      }
    }
  }

  void _toggleFavourite(Track track) {
    setState(() {
      if (!_favourites.add(track.title)) {
        _favourites.remove(track.title);
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return LayoutBuilder(
      builder: (context, constraints) {
        final wide = constraints.maxWidth >= 850;
        return Scaffold(
          body: SafeArea(
            child: Row(
              children: [
                if (wide) _buildRail(),
                Expanded(
                  child: Column(
                    children: [
                      _buildTopBar(wide),
                      Expanded(child: _buildPage()),
                      _buildPlayerBar(),
                      if (!wide) _buildBottomNavigation(),
                    ],
                  ),
                ),
              ],
            ),
          ),
        );
      },
    );
  }

  Widget _buildRail() {
    return Container(
      width: 218,
      decoration: const BoxDecoration(
        color: Color(0xFF101216),
        border: Border(right: BorderSide(color: Color(0xFF252830))),
      ),
      padding: const EdgeInsets.fromLTRB(20, 26, 12, 18),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          _brand(),
          const SizedBox(height: 48),
          const _Eyebrow('MENU'),
          const SizedBox(height: 12),
          _railItem(Icons.grid_view_rounded, 'Discover', AurelPage.home),
          _railItem(Icons.search_rounded, 'Search', AurelPage.search),
          _railItem(Icons.library_music_rounded, 'Your library', AurelPage.library),
          const Spacer(),
          const Divider(color: Color(0xFF292C33)),
          const SizedBox(height: 12),
          const Text('AUREL', style: TextStyle(color: _gold, letterSpacing: 2, fontSize: 11)),
          const SizedBox(height: 5),
          const Text('The art of sound', style: TextStyle(color: _muted, fontSize: 11)),
        ],
      ),
    );
  }

  Widget _brand() {
    return Row(
      children: [
        Container(
          width: 34,
          height: 34,
          decoration: BoxDecoration(
            borderRadius: BorderRadius.circular(11),
            gradient: const LinearGradient(colors: [_gold, Color(0xFF92764A)]),
          ),
          child: const Icon(Icons.graphic_eq_rounded, color: _ink, size: 22),
        ),
        const SizedBox(width: 10),
        const Text(
          'AUREL',
          style: TextStyle(
            color: Color(0xFFF2E7D0),
            fontSize: 19,
            fontWeight: FontWeight.w800,
            letterSpacing: 3,
          ),
        ),
      ],
    );
  }

  Widget _railItem(IconData icon, String label, AurelPage page) {
    final selected = _page == page;
    return Padding(
      padding: const EdgeInsets.only(bottom: 7),
      child: ListTile(
        dense: true,
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
        selected: selected,
        selectedTileColor: const Color(0xFF29251E),
        leading: Icon(icon, color: selected ? _gold : _muted, size: 21),
        title: Text(
          label,
          style: TextStyle(
            color: selected ? _gold : const Color(0xFFB9BDC6),
            fontWeight: selected ? FontWeight.w600 : FontWeight.w400,
          ),
        ),
        onTap: () => setState(() => _page = page),
      ),
    );
  }

  Widget _buildTopBar(bool wide) {
    return Padding(
      padding: EdgeInsets.fromLTRB(wide ? 30 : 20, 18, 20, 12),
      child: Row(
        children: [
          if (!wide) ...[
            _brand(),
            const Spacer(),
          ] else
            const Spacer(),
          IconButton(
            tooltip: 'Import audio files',
            onPressed: _importAudio,
            icon: const Icon(Icons.add_rounded, color: _gold),
          ),
          const SizedBox(width: 8),
          CircleAvatar(
            radius: 17,
            backgroundColor: _panelSoft,
            child: const Icon(Icons.person_outline_rounded, color: _gold, size: 19),
          ),
        ],
      ),
    );
  }

  Widget _buildPage() {
    switch (_page) {
      case AurelPage.home:
        return _homePage();
      case AurelPage.search:
        return _searchPage();
      case AurelPage.library:
        return _libraryPage();
    }
  }

  Widget _homePage() {
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 28),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          const _Eyebrow('YOUR SOUND, YOUR WORLD'),
          const SizedBox(height: 9),
          Text('Good evening.', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('A little something for every moment.', style: TextStyle(color: _muted)),
          const SizedBox(height: 25),
          _featuredCard(),
          const SizedBox(height: 30),
          _sectionHeading('Made for your mood', 'Explore'),
          const SizedBox(height: 15),
          SizedBox(
            height: 145,
            child: ListView(
              scrollDirection: Axis.horizontal,
              children: const [
                _MoodCard(title: 'Deep Focus', subtitle: 'Stay in the zone', icon: Icons.blur_on_rounded),
                _MoodCard(title: 'After Hours', subtitle: 'When the city sleeps', icon: Icons.nightlight_round),
                _MoodCard(title: 'Golden Days', subtitle: 'Feel-good sounds', icon: Icons.wb_sunny_outlined),
              ],
            ),
          ),
          const SizedBox(height: 30),
          _sectionHeading('Recently played', 'See all'),
          const SizedBox(height: 12),
          ..._tracks.map(_trackTile),
        ],
      ),
    );
  }

  Widget _featuredCard() {
    return Container(
      width: double.infinity,
      padding: const EdgeInsets.all(23),
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(22),
        gradient: const LinearGradient(
          begin: Alignment.topLeft,
          end: Alignment.bottomRight,
          colors: [Color(0xFF514638), Color(0xFF26242A), Color(0xFF17191F)],
        ),
        border: Border.all(color: const Color(0xFF6C5B40).withValues(alpha: 0.45)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          const _Eyebrow('AUREL EDITION  /  001'),
          const SizedBox(height: 13),
          const Text('Find your\nfrequency.', style: TextStyle(fontSize: 31, height: 1.08, fontWeight: FontWeight.w700, color: Color(0xFFF6EBD7))),
          const SizedBox(height: 9),
          const Text('A world of sound, curated around you.', style: TextStyle(color: Color(0xFFD1C4AE))),
          const SizedBox(height: 20),
          FilledButton.icon(
            onPressed: () => _playTrack(demoTracks.first),
            style: FilledButton.styleFrom(
              backgroundColor: _gold,
              foregroundColor: _ink,
              padding: const EdgeInsets.symmetric(horizontal: 18, vertical: 13),
            ),
            icon: const Icon(Icons.play_arrow_rounded),
            label: const Text('Start listening'),
          ),
        ],
      ),
    );
  }

  Widget _sectionHeading(String title, String action) {
    return Row(
      children: [
        Expanded(child: Text(title, style: const TextStyle(fontSize: 19, fontWeight: FontWeight.w700, color: Color(0xFFF1F0ED)))),
        TextButton(onPressed: () {}, child: Text(action, style: const TextStyle(color: _gold))),
      ],
    );
  }

  Widget _trackTile(Track track) {
    final favourite = _favourites.contains(track.title);
    return Padding(
      padding: const EdgeInsets.only(bottom: 7),
      child: ListTile(
        contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
        leading: _cover(track, 48),
        title: Text(track.title, style: const TextStyle(color: Color(0xFFF0F0EE), fontWeight: FontWeight.w600)),
        subtitle: Text(track.artist, style: const TextStyle(color: _muted, fontSize: 12)),
        trailing: Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            IconButton(
              tooltip: favourite ? 'Remove from favourites' : 'Add to favourites',
              onPressed: () => _toggleFavourite(track),
              icon: Icon(favourite ? Icons.favorite_rounded : Icons.favorite_border_rounded, color: favourite ? _gold : _muted, size: 20),
            ),
            Text(track.duration, style: const TextStyle(color: _muted, fontSize: 12)),
            const SizedBox(width: 8),
            IconButton(
              onPressed: () => _playTrack(track),
              icon: const Icon(Icons.play_circle_outline_rounded, color: _gold, size: 27),
            ),
          ],
        ),
        onTap: () => _playTrack(track),
      ),
    );
  }

  Widget _searchPage() {
    return Padding(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text('Search', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('Find tracks, artists, albums and more.', style: TextStyle(color: _muted)),
          const SizedBox(height: 22),
          TextField(
            decoration: InputDecoration(
              hintText: 'What do you want to listen to?',
              hintStyle: const TextStyle(color: _muted),
              prefixIcon: const Icon(Icons.search_rounded, color: _gold),
              filled: true,
              fillColor: _panel,
              border: OutlineInputBorder(borderRadius: BorderRadius.circular(15), borderSide: BorderSide.none),
            ),
          ),
          const SizedBox(height: 24),
          const _Eyebrow('TRENDING IN AUREL'),
          const SizedBox(height: 12),
          Expanded(child: ListView(children: _tracks.map(_trackTile).toList())),
        ],
      ),
    );
  }

  Widget _libraryPage() {
    final favourites = _tracks.where((track) => _favourites.contains(track.title)).toList();
    return Padding(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text('Your library', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('Your music, collected in one place.', style: TextStyle(color: _muted)),
          const SizedBox(height: 22),
          _libraryAction(Icons.favorite_rounded, 'Liked songs', '${favourites.length} tracks'),
          _libraryAction(Icons.history_rounded, 'Recently played', 'Your listening history'),
          _libraryAction(Icons.queue_music_rounded, 'Your playlists', 'Create your first collection'),
          const SizedBox(height: 20),
          const _Eyebrow('LIKED TRACKS'),
          const SizedBox(height: 10),
          Expanded(
            child: favourites.isEmpty
                ? const Center(child: Text('Your favourite tracks will appear here.', style: TextStyle(color: _muted)))
                : ListView(children: favourites.map(_trackTile).toList()),
          ),
        ],
      ),
    );
  }

  Widget _libraryAction(IconData icon, String title, String subtitle) {
    return ListTile(
      contentPadding: const EdgeInsets.symmetric(horizontal: 5),
      leading: Container(
        width: 45,
        height: 45,
        decoration: BoxDecoration(color: _panelSoft, borderRadius: BorderRadius.circular(12)),
        child: Icon(icon, color: _gold),
      ),
      title: Text(title, style: const TextStyle(fontWeight: FontWeight.w600)),
      subtitle: Text(subtitle, style: const TextStyle(color: _muted, fontSize: 12)),
      trailing: const Icon(Icons.chevron_right_rounded, color: _muted),
      onTap: () {},
    );
  }

  Widget _cover(Track track, double size) {
    return Container(
      width: size,
      height: size,
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(10),
        gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: track.colors),
      ),
      child: Icon(Icons.graphic_eq_rounded, color: Colors.white.withValues(alpha: 0.78), size: size * 0.48),
    );
  }

  Widget _buildPlayerBar() {
    return Container(
      margin: const EdgeInsets.fromLTRB(12, 4, 12, 8),
      padding: const EdgeInsets.symmetric(horizontal: 13, vertical: 9),
      decoration: BoxDecoration(
        color: const Color(0xFF1A1C21),
        borderRadius: BorderRadius.circular(16),
        border: Border.all(color: const Color(0xFF30333A)),
      ),
      child: Row(
        children: [
          _cover(_currentTrack, 43),
          const SizedBox(width: 11),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              mainAxisSize: MainAxisSize.min,
              children: [
                Text(_currentTrack.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(fontWeight: FontWeight.w600, fontSize: 13)),
                Text(_currentTrack.artist, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: _muted, fontSize: 11)),
              ],
            ),
          ),
          IconButton(
            tooltip: 'Previous track',
            onPressed: () {
              final playable = _tracks.where((track) => track.path != null).toList();
              if (playable.isEmpty) return;
              final index = playable.indexOf(_currentTrack);
              _playTrack(playable[(index - 1 + playable.length) % playable.length]);
            },
            icon: const Icon(Icons.skip_previous_rounded, color: _muted),
          ),
          IconButton.filled(
            tooltip: _isPlaying ? 'Pause' : 'Play',
            style: IconButton.styleFrom(backgroundColor: _gold, foregroundColor: _ink),
            onPressed: () {
              if (_audioPlayer.playing) {
                _audioPlayer.pause();
              } else if (_currentTrack.path != null) {
                _audioPlayer.play();
              } else {
                _importAudio();
              }
            },
            icon: Icon(_isPlaying ? Icons.pause_rounded : Icons.play_arrow_rounded),
          ),
          IconButton(
            tooltip: 'Next track',
            onPressed: () {
              final playable = _tracks.where((track) => track.path != null).toList();
              if (playable.isEmpty) return;
              final index = playable.indexOf(_currentTrack);
              _playTrack(playable[(index + 1) % playable.length]);
            },
            icon: const Icon(Icons.skip_next_rounded, color: _muted),
          ),
        ],
      ),
    );
  }

  Widget _buildBottomNavigation() {
    return NavigationBar(
      height: 65,
      backgroundColor: const Color(0xFF101216),
      indicatorColor: const Color(0xFF393124),
      selectedIndex: _page.index,
      onDestinationSelected: (index) => setState(() => _page = AurelPage.values[index]),
      destinations: const [
        NavigationDestination(icon: Icon(Icons.grid_view_rounded), label: 'Home'),
        NavigationDestination(icon: Icon(Icons.search_rounded), label: 'Search'),
        NavigationDestination(icon: Icon(Icons.library_music_rounded), label: 'Library'),
      ],
    );
  }
}

class _MoodCard extends StatelessWidget {
  const _MoodCard({required this.title, required this.subtitle, required this.icon});

  final String title;
  final String subtitle;
  final IconData icon;

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 190,
      margin: const EdgeInsets.only(right: 11),
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: _panel,
        borderRadius: BorderRadius.circular(17),
        border: Border.all(color: const Color(0xFF292C33)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        mainAxisAlignment: MainAxisAlignment.spaceBetween,
        children: [
          Icon(icon, color: _gold, size: 25),
          Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(title, style: const TextStyle(fontWeight: FontWeight.w700, color: Color(0xFFF0EEE9))),
              const SizedBox(height: 3),
              Text(subtitle, style: const TextStyle(color: _muted, fontSize: 11)),
            ],
          ),
        ],
      ),
    );
  }
}

class _Eyebrow extends StatelessWidget {
  const _Eyebrow(this.label);

  final String label;

  @override
  Widget build(BuildContext context) {
    return Text(
      label,
      style: const TextStyle(color: _gold, fontSize: 10, fontWeight: FontWeight.w700, letterSpacing: 1.8),
    );
  }
}
), '');
        return Track(
          title: name,
          artist: 'Local audio',
          album: 'On this device',
          duration: '--:--',
          path: file.path,
          colors: const [Color(0xFF80684F), Color(0xFF292A38)],
        );
      }).toList();
      if (!mounted) return;
      setState(() => _tracks.insertAll(0, imported));
      if (imported.isNotEmpty) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('${imported.length} audio file(s) added to your library.')),
        );
      }
    } catch (error) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Could not import audio: $error')),
        );
      }
    }
  }

  void _playTrack(Track track) {
    setState(() {
      _currentTrack = track;
      _isPlaying = true;
    });
  }

  void _toggleFavourite(Track track) {
    setState(() {
      if (!_favourites.add(track.title)) {
        _favourites.remove(track.title);
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return LayoutBuilder(
      builder: (context, constraints) {
        final wide = constraints.maxWidth >= 850;
        return Scaffold(
          body: SafeArea(
            child: Row(
              children: [
                if (wide) _buildRail(),
                Expanded(
                  child: Column(
                    children: [
                      _buildTopBar(wide),
                      Expanded(child: _buildPage()),
                      _buildPlayerBar(),
                      if (!wide) _buildBottomNavigation(),
                    ],
                  ),
                ),
              ],
            ),
          ),
        );
      },
    );
  }

  Widget _buildRail() {
    return Container(
      width: 218,
      decoration: const BoxDecoration(
        color: Color(0xFF101216),
        border: Border(right: BorderSide(color: Color(0xFF252830))),
      ),
      padding: const EdgeInsets.fromLTRB(20, 26, 12, 18),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          _brand(),
          const SizedBox(height: 48),
          const _Eyebrow('MENU'),
          const SizedBox(height: 12),
          _railItem(Icons.grid_view_rounded, 'Discover', AurelPage.home),
          _railItem(Icons.search_rounded, 'Search', AurelPage.search),
          _railItem(Icons.library_music_rounded, 'Your library', AurelPage.library),
          const Spacer(),
          const Divider(color: Color(0xFF292C33)),
          const SizedBox(height: 12),
          const Text('AUREL', style: TextStyle(color: _gold, letterSpacing: 2, fontSize: 11)),
          const SizedBox(height: 5),
          const Text('The art of sound', style: TextStyle(color: _muted, fontSize: 11)),
        ],
      ),
    );
  }

  Widget _brand() {
    return Row(
      children: [
        Container(
          width: 34,
          height: 34,
          decoration: BoxDecoration(
            borderRadius: BorderRadius.circular(11),
            gradient: const LinearGradient(colors: [_gold, Color(0xFF92764A)]),
          ),
          child: const Icon(Icons.graphic_eq_rounded, color: _ink, size: 22),
        ),
        const SizedBox(width: 10),
        const Text(
          'AUREL',
          style: TextStyle(
            color: Color(0xFFF2E7D0),
            fontSize: 19,
            fontWeight: FontWeight.w800,
            letterSpacing: 3,
          ),
        ),
      ],
    );
  }

  Widget _railItem(IconData icon, String label, AurelPage page) {
    final selected = _page == page;
    return Padding(
      padding: const EdgeInsets.only(bottom: 7),
      child: ListTile(
        dense: true,
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
        selected: selected,
        selectedTileColor: const Color(0xFF29251E),
        leading: Icon(icon, color: selected ? _gold : _muted, size: 21),
        title: Text(
          label,
          style: TextStyle(
            color: selected ? _gold : const Color(0xFFB9BDC6),
            fontWeight: selected ? FontWeight.w600 : FontWeight.w400,
          ),
        ),
        onTap: () => setState(() => _page = page),
      ),
    );
  }

  Widget _buildTopBar(bool wide) {
    return Padding(
      padding: EdgeInsets.fromLTRB(wide ? 30 : 20, 18, 20, 12),
      child: Row(
        children: [
          if (!wide) ...[
            _brand(),
            const Spacer(),
          ] else
            const Spacer(),
          IconButton(
            tooltip: 'Notifications',
            onPressed: () {},
            icon: const Icon(Icons.notifications_none_rounded, color: _muted),
          ),
          const SizedBox(width: 8),
          CircleAvatar(
            radius: 17,
            backgroundColor: _panelSoft,
            child: const Icon(Icons.person_outline_rounded, color: _gold, size: 19),
          ),
        ],
      ),
    );
  }

  Widget _buildPage() {
    switch (_page) {
      case AurelPage.home:
        return _homePage();
      case AurelPage.search:
        return _searchPage();
      case AurelPage.library:
        return _libraryPage();
    }
  }

  Widget _homePage() {
    return SingleChildScrollView(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 28),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          const _Eyebrow('YOUR SOUND, YOUR WORLD'),
          const SizedBox(height: 9),
          Text('Good evening.', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('A little something for every moment.', style: TextStyle(color: _muted)),
          const SizedBox(height: 25),
          _featuredCard(),
          const SizedBox(height: 30),
          _sectionHeading('Made for your mood', 'Explore'),
          const SizedBox(height: 15),
          SizedBox(
            height: 145,
            child: ListView(
              scrollDirection: Axis.horizontal,
              children: const [
                _MoodCard(title: 'Deep Focus', subtitle: 'Stay in the zone', icon: Icons.blur_on_rounded),
                _MoodCard(title: 'After Hours', subtitle: 'When the city sleeps', icon: Icons.nightlight_round),
                _MoodCard(title: 'Golden Days', subtitle: 'Feel-good sounds', icon: Icons.wb_sunny_outlined),
              ],
            ),
          ),
          const SizedBox(height: 30),
          _sectionHeading('Recently played', 'See all'),
          const SizedBox(height: 12),
          ...demoTracks.map(_trackTile),
        ],
      ),
    );
  }

  Widget _featuredCard() {
    return Container(
      width: double.infinity,
      padding: const EdgeInsets.all(23),
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(22),
        gradient: const LinearGradient(
          begin: Alignment.topLeft,
          end: Alignment.bottomRight,
          colors: [Color(0xFF514638), Color(0xFF26242A), Color(0xFF17191F)],
        ),
        border: Border.all(color: const Color(0xFF6C5B40).withValues(alpha: 0.45)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          const _Eyebrow('AUREL EDITION  /  001'),
          const SizedBox(height: 13),
          const Text('Find your\nfrequency.', style: TextStyle(fontSize: 31, height: 1.08, fontWeight: FontWeight.w700, color: Color(0xFFF6EBD7))),
          const SizedBox(height: 9),
          const Text('A world of sound, curated around you.', style: TextStyle(color: Color(0xFFD1C4AE))),
          const SizedBox(height: 20),
          FilledButton.icon(
            onPressed: () => _playTrack(demoTracks.first),
            style: FilledButton.styleFrom(
              backgroundColor: _gold,
              foregroundColor: _ink,
              padding: const EdgeInsets.symmetric(horizontal: 18, vertical: 13),
            ),
            icon: const Icon(Icons.play_arrow_rounded),
            label: const Text('Start listening'),
          ),
        ],
      ),
    );
  }

  Widget _sectionHeading(String title, String action) {
    return Row(
      children: [
        Expanded(child: Text(title, style: const TextStyle(fontSize: 19, fontWeight: FontWeight.w700, color: Color(0xFFF1F0ED)))),
        TextButton(onPressed: () {}, child: Text(action, style: const TextStyle(color: _gold))),
      ],
    );
  }

  Widget _trackTile(Track track) {
    final favourite = _favourites.contains(track.title);
    return Padding(
      padding: const EdgeInsets.only(bottom: 7),
      child: ListTile(
        contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
        leading: _cover(track, 48),
        title: Text(track.title, style: const TextStyle(color: Color(0xFFF0F0EE), fontWeight: FontWeight.w600)),
        subtitle: Text(track.artist, style: const TextStyle(color: _muted, fontSize: 12)),
        trailing: Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            IconButton(
              tooltip: favourite ? 'Remove from favourites' : 'Add to favourites',
              onPressed: () => _toggleFavourite(track),
              icon: Icon(favourite ? Icons.favorite_rounded : Icons.favorite_border_rounded, color: favourite ? _gold : _muted, size: 20),
            ),
            Text(track.duration, style: const TextStyle(color: _muted, fontSize: 12)),
            const SizedBox(width: 8),
            IconButton(
              onPressed: () => _playTrack(track),
              icon: const Icon(Icons.play_circle_outline_rounded, color: _gold, size: 27),
            ),
          ],
        ),
        onTap: () => _playTrack(track),
      ),
    );
  }

  Widget _searchPage() {
    return Padding(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text('Search', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('Find tracks, artists, albums and more.', style: TextStyle(color: _muted)),
          const SizedBox(height: 22),
          TextField(
            decoration: InputDecoration(
              hintText: 'What do you want to listen to?',
              hintStyle: const TextStyle(color: _muted),
              prefixIcon: const Icon(Icons.search_rounded, color: _gold),
              filled: true,
              fillColor: _panel,
              border: OutlineInputBorder(borderRadius: BorderRadius.circular(15), borderSide: BorderSide.none),
            ),
          ),
          const SizedBox(height: 24),
          const _Eyebrow('TRENDING IN AUREL'),
          const SizedBox(height: 12),
          Expanded(child: ListView(children: demoTracks.map(_trackTile).toList())),
        ],
      ),
    );
  }

  Widget _libraryPage() {
    final favourites = demoTracks.where((track) => _favourites.contains(track.title)).toList();
    return Padding(
      padding: const EdgeInsets.fromLTRB(24, 12, 24, 24),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text('Your library', style: Theme.of(context).textTheme.headlineLarge),
          const SizedBox(height: 8),
          const Text('Your music, collected in one place.', style: TextStyle(color: _muted)),
          const SizedBox(height: 22),
          _libraryAction(Icons.favorite_rounded, 'Liked songs', '${favourites.length} tracks'),
          _libraryAction(Icons.history_rounded, 'Recently played', 'Your listening history'),
          _libraryAction(Icons.queue_music_rounded, 'Your playlists', 'Create your first collection'),
          const SizedBox(height: 20),
          const _Eyebrow('LIKED TRACKS'),
          const SizedBox(height: 10),
          Expanded(
            child: favourites.isEmpty
                ? const Center(child: Text('Your favourite tracks will appear here.', style: TextStyle(color: _muted)))
                : ListView(children: favourites.map(_trackTile).toList()),
          ),
        ],
      ),
    );
  }

  Widget _libraryAction(IconData icon, String title, String subtitle) {
    return ListTile(
      contentPadding: const EdgeInsets.symmetric(horizontal: 5),
      leading: Container(
        width: 45,
        height: 45,
        decoration: BoxDecoration(color: _panelSoft, borderRadius: BorderRadius.circular(12)),
        child: Icon(icon, color: _gold),
      ),
      title: Text(title, style: const TextStyle(fontWeight: FontWeight.w600)),
      subtitle: Text(subtitle, style: const TextStyle(color: _muted, fontSize: 12)),
      trailing: const Icon(Icons.chevron_right_rounded, color: _muted),
      onTap: () {},
    );
  }

  Widget _cover(Track track, double size) {
    return Container(
      width: size,
      height: size,
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(10),
        gradient: LinearGradient(begin: Alignment.topLeft, end: Alignment.bottomRight, colors: track.colors),
      ),
      child: Icon(Icons.graphic_eq_rounded, color: Colors.white.withValues(alpha: 0.78), size: size * 0.48),
    );
  }

  Widget _buildPlayerBar() {
    return Container(
      margin: const EdgeInsets.fromLTRB(12, 4, 12, 8),
      padding: const EdgeInsets.symmetric(horizontal: 13, vertical: 9),
      decoration: BoxDecoration(
        color: const Color(0xFF1A1C21),
        borderRadius: BorderRadius.circular(16),
        border: Border.all(color: const Color(0xFF30333A)),
      ),
      child: Row(
        children: [
          _cover(_currentTrack, 43),
          const SizedBox(width: 11),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              mainAxisSize: MainAxisSize.min,
              children: [
                Text(_currentTrack.title, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(fontWeight: FontWeight.w600, fontSize: 13)),
                Text(_currentTrack.artist, maxLines: 1, overflow: TextOverflow.ellipsis, style: const TextStyle(color: _muted, fontSize: 11)),
              ],
            ),
          ),
          IconButton(
            tooltip: 'Previous track',
            onPressed: () {
              final index = demoTracks.indexOf(_currentTrack);
              _playTrack(demoTracks[(index - 1 + demoTracks.length) % demoTracks.length]);
            },
            icon: const Icon(Icons.skip_previous_rounded, color: _muted),
          ),
          IconButton.filled(
            tooltip: _isPlaying ? 'Pause' : 'Play',
            style: IconButton.styleFrom(backgroundColor: _gold, foregroundColor: _ink),
            onPressed: () => setState(() => _isPlaying = !_isPlaying),
            icon: Icon(_isPlaying ? Icons.pause_rounded : Icons.play_arrow_rounded),
          ),
          IconButton(
            tooltip: 'Next track',
            onPressed: () {
              final index = demoTracks.indexOf(_currentTrack);
              _playTrack(demoTracks[(index + 1) % demoTracks.length]);
            },
            icon: const Icon(Icons.skip_next_rounded, color: _muted),
          ),
        ],
      ),
    );
  }

  Widget _buildBottomNavigation() {
    return NavigationBar(
      height: 65,
      backgroundColor: const Color(0xFF101216),
      indicatorColor: const Color(0xFF393124),
      selectedIndex: _page.index,
      onDestinationSelected: (index) => setState(() => _page = AurelPage.values[index]),
      destinations: const [
        NavigationDestination(icon: Icon(Icons.grid_view_rounded), label: 'Home'),
        NavigationDestination(icon: Icon(Icons.search_rounded), label: 'Search'),
        NavigationDestination(icon: Icon(Icons.library_music_rounded), label: 'Library'),
      ],
    );
  }
}

class _MoodCard extends StatelessWidget {
  const _MoodCard({required this.title, required this.subtitle, required this.icon});

  final String title;
  final String subtitle;
  final IconData icon;

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 190,
      margin: const EdgeInsets.only(right: 11),
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: _panel,
        borderRadius: BorderRadius.circular(17),
        border: Border.all(color: const Color(0xFF292C33)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        mainAxisAlignment: MainAxisAlignment.spaceBetween,
        children: [
          Icon(icon, color: _gold, size: 25),
          Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(title, style: const TextStyle(fontWeight: FontWeight.w700, color: Color(0xFFF0EEE9))),
              const SizedBox(height: 3),
              Text(subtitle, style: const TextStyle(color: _muted, fontSize: 11)),
            ],
          ),
        ],
      ),
    );
  }
}

class _Eyebrow extends StatelessWidget {
  const _Eyebrow(this.label);

  final String label;

  @override
  Widget build(BuildContext context) {
    return Text(
      label,
      style: const TextStyle(color: _gold, fontSize: 10, fontWeight: FontWeight.w700, letterSpacing: 1.8),
    );
  }
}
