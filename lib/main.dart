import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:video_player/video_player.dart';
import 'package:http/http.dart' as http;
import 'package:shared_preferences/shared_preferences.dart';

const ink = Color(0xFF101418);
const surface = Color(0xFF1B2329);
const accent = Color(0xFF28C5B8);

void main() => runApp(const MediaHomeApp());

class MediaHomeApp extends StatelessWidget {
  const MediaHomeApp({super.key});
  @override
  Widget build(BuildContext context) => MaterialApp(
    title: 'AUREL Media',
    debugShowCheckedModeBanner: false,
    theme: ThemeData(useMaterial3: true, brightness: Brightness.dark, scaffoldBackgroundColor: ink, colorScheme: const ColorScheme.dark(primary: accent, surface: surface)),
    home: const LibraryPage(),
  );
}

class MediaItem {
  const MediaItem({required this.id, required this.title, required this.type, required this.extension, required this.size});
  final String id, title, type, extension;
  final int size;
  factory MediaItem.fromJson(Map<String, dynamic> json) => MediaItem(
    id: json['id'] as String,
    title: json['title'] as String,
    type: json['type'] as String,
    extension: json['extension'] as String,
    size: (json['size'] as num).toInt(),
  );
}

class LibraryPage extends StatefulWidget {
  const LibraryPage({super.key});
  @override
  State<LibraryPage> createState() => _LibraryPageState();
}

class _LibraryPageState extends State<LibraryPage> {
  final urlController = TextEditingController();
  final tokenController = TextEditingController();
  List<MediaItem> items = [];
  bool loading = false;
  String? error;
  String filter = 'Tout';

  @override
  void initState() { super.initState(); _restore(); }
  Future<void> _restore() async {
    final prefs = await SharedPreferences.getInstance();
    urlController.text = prefs.getString('server_url') ?? 'http://192.168.1.10:8096';
    tokenController.text = prefs.getString('server_token') ?? '';
    if (tokenController.text.isNotEmpty) _loadLibrary();
  }
  @override
  void dispose() { urlController.dispose(); tokenController.dispose(); super.dispose(); }

  Uri _uri(String path) {
    final base = urlController.text.trim().replaceAll(RegExp(r'/+$'), '');
    return Uri.parse('$base$path');
  }
  Map<String, String> get _headers => {'Authorization': 'Bearer ${tokenController.text.trim()}'};

  Future<void> _connect() async {
    final prefs = await SharedPreferences.getInstance();
    await prefs.setString('server_url', urlController.text.trim());
    await prefs.setString('server_token', tokenController.text.trim());
    await _loadLibrary();
  }
  Future<void> _loadLibrary() async {
    if (!mounted) return;
    setState(() { loading = true; error = null; });
    try {
      final response = await http.get(_uri('/api/library'), headers: _headers).timeout(const Duration(seconds: 15));
      if (response.statusCode != 200) throw Exception('Réponse du serveur : ${response.statusCode}');
      final data = jsonDecode(response.body) as Map<String, dynamic>;
      final list = (data['items'] as List).map((e) => MediaItem.fromJson(e as Map<String, dynamic>)).toList();
      if (mounted) setState(() { items = list; loading = false; });
    } catch (e) {
      if (mounted) setState(() { loading = false; error = 'Connexion impossible. Vérifie que le serveur est lancé et que le téléphone utilise le même réseau Wi-Fi. ($e)'; });
    }
  }
  List<MediaItem> get visibleItems => items.where((m) => filter == 'Tout' || (filter == 'Films' ? m.type == 'movie' : m.type == 'episode')).toList();
  String _size(int bytes) => bytes >= 1073741824 ? '${(bytes / 1073741824).toStringAsFixed(1)} Go' : '${(bytes / 1048576).toStringAsFixed(0)} Mo';

  @override
  Widget build(BuildContext context) => Scaffold(
    appBar: AppBar(title: const Text('AUREL MEDIA', style: TextStyle(fontWeight: FontWeight.w900, letterSpacing: 2)), actions: [IconButton(onPressed: _settings, icon: const Icon(Icons.dns_outlined), tooltip: 'Serveur')]),
    body: RefreshIndicator(onRefresh: _loadLibrary, child: ListView(
      padding: const EdgeInsets.fromLTRB(18, 12, 18, 28),
      children: [
        Container(padding: const EdgeInsets.all(20), decoration: BoxDecoration(gradient: const LinearGradient(colors: [Color(0xFF174D50), Color(0xFF202B34)]), borderRadius: BorderRadius.circular(22)), child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          const Text('VOTRE CINÉMA PRIVÉ', style: TextStyle(color: Colors.white70, fontSize: 11, letterSpacing: 2, fontWeight: FontWeight.bold)),
          const SizedBox(height: 8), const Text('Vos films.\nChez vous.', style: TextStyle(fontSize: 30, height: 1.05, fontWeight: FontWeight.w900)),
          const SizedBox(height: 16), Row(children: [const Icon(Icons.video_library_outlined, color: accent), const SizedBox(width: 8), Text('${items.length} vidéos dans votre bibliothèque', style: const TextStyle(color: Colors.white70))]),
        ])),
        const SizedBox(height: 20),
        Row(children: [const Expanded(child: Text('Ma bibliothèque', style: TextStyle(fontSize: 21, fontWeight: FontWeight.bold))), IconButton(onPressed: _loadLibrary, icon: const Icon(Icons.refresh))]),
        SegmentedButton<String>(segments: const [ButtonSegment(value: 'Tout', label: Text('Tout')), ButtonSegment(value: 'Films', label: Text('Films')), ButtonSegment(value: 'Séries', label: Text('Séries'))], selected: {filter}, onSelectionChanged: (v) => setState(() => filter = v.first)),
        const SizedBox(height: 14),
        if (loading) const Padding(padding: EdgeInsets.all(35), child: Center(child: CircularProgressIndicator())),
        if (error != null) Container(padding: const EdgeInsets.all(16), decoration: BoxDecoration(color: surface, borderRadius: BorderRadius.circular(14)), child: Column(children: [const Icon(Icons.cloud_off, size: 35, color: accent), const SizedBox(height: 10), Text(error!, textAlign: TextAlign.center), const SizedBox(height: 12), FilledButton(onPressed: _settings, child: const Text('Configurer le serveur'))])),
        if (!loading && error == null && visibleItems.isEmpty) Padding(padding: const EdgeInsets.all(30), child: Column(children: [const Icon(Icons.movie_filter_outlined, size: 48, color: accent), const SizedBox(height: 12), const Text('Aucune vidéo trouvée', style: TextStyle(fontWeight: FontWeight.bold, fontSize: 17)), const SizedBox(height: 5), const Text('Ajoute des films dans le dossier surveillé par ton serveur, puis actualise.', textAlign: TextAlign.center, style: TextStyle(color: Colors.white60))])),
        ...visibleItems.map((item) => Card(color: surface, margin: const EdgeInsets.only(bottom: 9), child: ListTile(
          leading: Container(width: 52, height: 62, decoration: BoxDecoration(color: const Color(0xFF26383C), borderRadius: BorderRadius.circular(9)), child: Icon(item.type == 'episode' ? Icons.live_tv : Icons.movie, color: accent, size: 27)),
          title: Text(item.title, maxLines: 2, overflow: TextOverflow.ellipsis, style: const TextStyle(fontWeight: FontWeight.bold)),
          subtitle: Text('${item.extension.toUpperCase()}  •  ${_size(item.size)}', style: const TextStyle(color: Colors.white54, fontSize: 11)),
          trailing: const Icon(Icons.play_circle_fill, color: accent, size: 30),
          onTap: () => Navigator.push(context, MaterialPageRoute(builder: (_) => VideoPage(item: item, baseUrl: urlController.text.trim(), token: tokenController.text.trim()))),
        ))),
      ],
    )),
  );

  Future<void> _settings() async {
    await showModalBottomSheet(context: context, isScrollControlled: true, backgroundColor: surface, builder: (context) => Padding(
      padding: EdgeInsets.fromLTRB(20, 22, 20, MediaQuery.of(context).viewInsets.bottom + 24),
      child: Column(mainAxisSize: MainAxisSize.min, crossAxisAlignment: CrossAxisAlignment.start, children: [
        const Text('Connexion au serveur', style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold)),
        const SizedBox(height: 8), const Text('Entre l’adresse locale affichée par le programme serveur sur ton ordinateur.', style: TextStyle(color: Colors.white60)),
        const SizedBox(height: 16), TextField(controller: urlController, keyboardType: TextInputType.url, decoration: const InputDecoration(labelText: 'Adresse du serveur', hintText: 'http://192.168.1.10:8096', border: OutlineInputBorder())),
        const SizedBox(height: 12), TextField(controller: tokenController, obscureText: true, decoration: const InputDecoration(labelText: 'Clé d’accès du serveur', border: OutlineInputBorder())),
        const SizedBox(height: 18), SizedBox(width: double.infinity, child: FilledButton(onPressed: () { Navigator.pop(context); _connect(); }, child: const Text('Enregistrer et se connecter'))),
      ]),
    ));
  }
}

class VideoPage extends StatefulWidget {
  const VideoPage({super.key, required this.item, required this.baseUrl, required this.token});
  final MediaItem item;
  final String baseUrl, token;
  @override
  State<VideoPage> createState() => _VideoPageState();
}
class _VideoPageState extends State<VideoPage> {
  VideoPlayerController? controller;
  String? error;
  @override
  void initState() { super.initState(); _start(); }
  Future<void> _start() async {
    final uri = Uri.parse('${widget.baseUrl.replaceAll(RegExp(r'/+$'), '')}/api/stream/${Uri.encodeComponent(widget.item.id)}');
    final c = VideoPlayerController.networkUrl(uri, httpHeaders: {'Authorization': 'Bearer ${widget.token}'});
    controller = c;
    try { await c.initialize(); await c.play(); if (mounted) setState(() {}); }
    catch (e) { if (mounted) setState(() => error = 'Lecture impossible : $e'); }
  }
  @override
  void dispose() { controller?.dispose(); super.dispose(); }
  @override
  Widget build(BuildContext context) {
    final c = controller;
    return Scaffold(backgroundColor: Colors.black, appBar: AppBar(title: Text(widget.item.title), backgroundColor: Colors.black), body: Center(child: error != null ? Padding(padding: const EdgeInsets.all(20), child: Text(error!, textAlign: TextAlign.center)) : c == null || !c.value.isInitialized ? const CircularProgressIndicator() : AspectRatio(aspectRatio: c.value.aspectRatio, child: Stack(alignment: Alignment.bottomCenter, children: [
      VideoPlayer(c),
      Container(color: Colors.black54, padding: const EdgeInsets.symmetric(horizontal: 12), child: Row(children: [IconButton(onPressed: () => setState(() => c.value.isPlaying ? c.pause() : c.play()), icon: Icon(c.value.isPlaying ? Icons.pause : Icons.play_arrow)), Expanded(child: VideoProgressIndicator(c, allowScrubbing: true, padding: const EdgeInsets.symmetric(vertical: 12))), IconButton(onPressed: () => c.seekTo(c.value.position + const Duration(seconds: 30)), icon: const Icon(Icons.forward_30))])),
    ]))));
  }
}
