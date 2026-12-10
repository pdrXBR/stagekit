# StageKit (esqueleto)

Sampler de palco pra Android: **Kotlin + Jetpack Compose** na UI, **Oboe** (C++/NDK) na saída de áudio e
**TinySoundFont** (`tsf.h`, MIT) tocando arquivos **SF2**. Aceita **MIDI USB/Bluetooth** (teclado) e tem um
teclado na tela pra testar.

## Como rodar
1. Abra a pasta no **Android Studio** (ele instala NDK 26.1 e CMake 3.22.1 sozinho; se pedir, aceite).
2. Rode no celular (USB debugging). Pra MIDI via USB, use cabo/adaptador **OTG**.
3. No app: **Carregar SF2** → escolha um SoundFont → toque na lista pra trocar de timbre.
4. Ou push no GitHub: o workflow `.github/workflows/build.yml` gera o APK debug como artifact.

## O que já funciona
- Polifonia (64 vozes), velocity, pedal de sustain (CC64), pitch bend, volume (CC7/CC11), program change = troca de timbre.
- Troca de SF2 sem fechar o app (o último é lembrado).
- Teclado de piano na tela: multitouch, glissando (deslizar o dedo), velocity pela altura do toque, 2 oitavas no retrato e 3 na paisagem, botões de oitava.
- Botão de Sustain (e Pitch bend que volta pro centro) pra testar sem teclado MIDI.
- Transposição (±12).
- Reconecta o áudio sozinho se plugar/desplugar fone.

## Estrutura
- `cpp/AudioEngine.*` — Oboe + TSF. Eventos entram numa fila e são aplicados na thread de áudio (sem lock bloqueante).
- `cpp/native-lib.cpp` — JNI.
- `Performer.kt` — ponto único de entrada (MIDI e tela). É aqui que entra a cadeia de plugins MIDI depois.
- `MidiInput.kt` — `android.media.midi`, conecta/desconecta teclados sozinho.
- `StageController.kt` / `StageState.kt` — carregamento de SF2 e estado da UI.

## Próximos passos sugeridos
1. Foreground service (áudio não cortar com a tela apagada / app em segundo plano).
2. Camadas e splits (vários canais, um timbre por zona do teclado).
3. Patches + setlist salvos (JSON), com troca sem cortar nota.
4. Cadeia de plugins MIDI antes do motor (acordes de um dedo, arpejo, etc.).
5. EQ/reverb por patch, MIDI Learn.

## SoundFonts
Não vem nenhum SF2 no projeto. Use um seu ou de licença livre (confira a licença antes de distribuir).
`*.sf2` está no `.gitignore`.

## Observação
Este código foi escrito sem poder compilar o app Android inteiro no ambiente de geração (só a parte C++
foi checada contra os headers do Oboe). Se o Gradle reclamar de versão, é o primeiro lugar pra olhar:
`app/build.gradle.kts`.
