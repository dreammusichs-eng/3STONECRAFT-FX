# TONECRAFT FX

Plugin de efeitos de áudio (VST3 + Standalone) em **JUCE 8 / C++17** para Windows 10/11 e FL Studio, com sete efeitos independentes.

> **Estado: Fase 2.** Sete efeitos em cadeia, parâmetros VST3 (automação), presets (fábrica + utilizador), vista da playlist com região, importação de áudio, medidores, master e CI. Divisão/duplicação de regiões, cadeias por região e Undo/Redo estão previstos (ver *Roadmap*). Nada na interface é decorativo: cada controlo está ligado a um parâmetro do motor.

## Efeitos

Cadeia em série: **CLEAN → DOUBLER → TAPE → DEMON → STUTTER → REVERSE → THROW**. Cada efeito tem ON/OFF (com fade), Mix (Dry/Wet) e controlos próprios.

| Efeito | Parâmetros | Notas |
|---|---|---|
| CLEAN | Gain, Low Cut, Low / Mid / High (EQ) | Transparente a 0 dB |
| STUTTER | Division, Repeats (1–8), Gate | Sincronizado ao BPM; repeats=1 → só gating |
| TAPE | Drive, Warmth, Tone, Wow, Flutter, Noise | Saturação assimétrica + atraso modulado |
| THROW | Sync/Time, Division, Feedback, Tone, PingPong | Delay estéreo, tempo suavizado |
| DOUBLER | Width, Delay, Detune | Em mono engrossa, não alarga |
| DEMON | Mode (Overdrive/Saturate/Clip/Fold), Drive, Tone, Level | |
| REVERSE | Division, Feedback | Bloco máximo de 4 s |

## Usar com a playlist do FL Studio

Um plugin VST3 **não consegue ler os clips da playlist**: só recebe o áudio que passa pelo canal do Mixer onde está inserido. Por isso:

1. Encaminha a pista/clip da playlist para um canal do Mixer e insere o TONECRAFT FX nesse canal.
2. Todos os 7 efeitos funcionam **ao mesmo tempo, em série** (CLEAN → DOUBLER → TAPE → DEMON → STUTTER → REVERSE → THROW). Liga cada um com o botão **ON** (fica colorido), ou usa **ALL ON**.
3. Em **Playlist**, o plugin desenha o áudio que passa enquanto o FL toca, na linha do tempo do arranjo. Arrasta para marcar uma região e liga **Efeitos só na região**: fora dela o áudio passa limpo (com fade de 10 ms); dentro, a cadeia completa.
4. Para editar um áudio completo de uma vez, exporta-o e importa em **Ficheiro**.

O STUTTER, REVERSE e THROW sincronizam com o BPM e o transporte do FL Studio.

## Presets

Botão **Preset** (menu): presets de fábrica para **todos os 7 efeitos ligados** (Trap Vocal, MAXIMO para ouvir cada efeito, Lo-fi Tape, Init) e presets por efeito (2 por efeito). **Guardar preset actual...** grava em `%APPDATA%\TONECRAFT FX\Presets\*.tcpreset`. Os presets não incluem master, ficheiro importado nem região.

## Áudio importado (WAV, AIFF, FLAC, OGG)

Botão **Carregar...** → o ficheiro é somado à entrada antes da cadeia de efeitos (por isso também funciona no Standalone sem host). Forma de onda real com **zoom** (roda do rato), **scroll** (Shift + roda), **região** (arrastar; duplo clique repõe) e cursor de reprodução. Controlos automatizáveis: Play, Loop, Host Sync (arranca com o transporte do FL Studio) e Gain. O caminho do ficheiro e a região ficam guardados no projecto. Limite: 15 minutos por ficheiro; a região é única (divisão/duplicação de regiões, cadeias por região e Undo/Redo ficam na Fase 3).

Também: **Master Gain**, **BPM** (usado apenas quando o host não fornece tempo, p. ex. no Standalone) e medidores de entrada/saída.

## Compilar (Windows)

Requisitos: Visual Studio 2022 (carga de trabalho C++), CMake ≥ 3.22, Git.

```powershell
git clone https://github.com/dreammusichs-eng/3STONECRAFT-FX.git
cd 3STONECRAFT-FX
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

O JUCE 8.0.4 é descarregado automaticamente. Resultados em `build/TonecraftFX_artefacts/Release/`:

- `VST3/TONECRAFT FX.vst3`
- `Standalone/TONECRAFT FX.exe`

## Instalar no FL Studio

1. Copia a pasta `TONECRAFT FX.vst3` para `C:\Program Files\Common Files\VST3\`.
2. FL Studio → *Options → Manage plugins* → *Find installed plugins* (com *Verify plugins* activo).
3. Adiciona **TONECRAFT FX** como efeito numa pista do Mixer (Slot → seleccionar plugin).
4. Para automatizar: botão direito num controlo → *Create automation clip*.

## Compilação automática e Releases

O workflow `.github/workflows/build.yml` compila no Windows (MSVC) em cada push para `main`, guarda o ZIP como *artifact* e actualiza a Release **latest** (separador *Releases* do repositório) com o VST3 e o Standalone. Para publicar uma Release com os binários:

```bash
git tag v0.1.0
git push origin v0.1.0
```

## Arquitectura

```
Source/
  DSP/            Common.h (Biquad, DelayLine), EffectBase.h e um .h por efeito
  Parameters.*    Layout APVTS (IDs estáveis, versionados)
  PluginProcessor.*  Cadeia, Dry/Wet com smoothing, master, transporte, medidores, estado
  Presets.*       Presets de fábrica e do utilizador (via parâmetros)
  TimelineCapture.h  Picos do áudio na linha do tempo do host (sem alocações no áudio)
  FilePlayer.*    Leitura e reprodução do ficheiro importado (sem locks na thread de áudio)
  WaveformView.*  Forma de onda, zoom/scroll e selecção de região
  PluginEditor.*  Interface escura gerada a partir dos parâmetros
```

Regras do motor: toda a memória é alocada em `prepareToPlay`; `processBlock` não aloca, não usa locks e não faz I/O; parâmetros lidos por ponteiros atómicos em cache; efeitos desligados não consomem CPU; blocos maiores do que o declarado pelo host são processados em fatias.

## Limitações conhecidas (Fase 1)

- Sem oversampling em TAPE/DEMON (pode haver aliasing com drive alto).
- TAPE tem um atraso fixo de ~3 ms (wow/flutter); usar Mix perto de 100 %.
- STUTTER/REVERSE alinham-se ao BPM no arranque do transporte; saltos/loops no host não ressincronizam a meio.
- REVERSE limita o bloco a 4 s.
- A captura da playlist só mostra o que já tocou (o VST3 não lê o arranjo à frente); a região de efeitos é única; sem divisão/duplicação de regiões, cadeias por região nem Undo/Redo.
- Os controlos usam o estilo base do JUCE (dark); o design final vem numa fase posterior.

## Roadmap

1. **Fase 3** – Várias regiões (dividir, duplicar, mover, eliminar), cadeias de efeitos por região, edição não destrutiva, Undo/Redo.
2. **Fase 4** – Oversampling, interface final, optimização de CPU.

## Licença

**AGPL-3.0** (ver `LICENSE`). O JUCE 8 é licenciado em AGPLv3 ou sob licença comercial; distribuir binários sob a opção AGPL obriga a disponibilizar o código-fonte. Se pretenderes distribuir de forma fechada, é necessária uma licença comercial do JUCE.
