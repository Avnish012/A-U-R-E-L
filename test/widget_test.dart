import 'package:flutter_test/flutter_test.dart';
import 'package:aurel_media/main.dart';

void main() {
  testWidgets('AUREL Media affiche son écran principal', (tester) async {
    await tester.pumpWidget(const MediaHomeApp());

    expect(find.text('AUREL MEDIA'), findsOneWidget);
    expect(find.text('VOTRE CINÉMA PRIVÉ'), findsOneWidget);
    expect(find.text('Ma bibliothèque'), findsOneWidget);
  });
}
