# TONECRAFT FX

Plugin de efeitos de áudio (VST3 + Standalone) em **JUCE 8 / C++17** para Windows 10/11 e FL Studio, com sete efeitos independentes.

> **Fluxo de desenho:** o plugin monitoriza o áudio sem aplicar efeitos durante a captura. Desenha um efeito em cada intervalo da waveform, renderiza um WAV e arrasta-o para a playlist do host. A captura é limitada a 180 segundos. Esta versão inicial não inclui Undo/Redo nem renderização de um projeto inteiro.

## Efeitos

O renderizador aplica o efeito escolhido em cada traço, com os parâmetros do respetivo módulo guardados quando o gesto termina. Os traços podem ser aplicados em vários pontos do mesmo take. Durante a captura, a monitorização e a saída ao vivo permanecem secas; fora da captura, a cadeia normal em tempo real continua disponível.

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
2. Fora do modo de captura, os sete efeitos continuam a funcionar em série. Usa os botões **ON**, **ALL ON** e **ALL OFF** para controlar a cadeia.
3. O botão **Capturar take** arma uma gravação. Inicia a reprodução no host para capturar até 180 segundos. Durante este modo, o áudio passa sem efeitos.
4. Depois de parar a captura, escolhe um efeito no seletor e ajusta os controlos do respetivo módulo. Arrasta sobre cada intervalo da waveform para criar traços. Cada gesto guarda os parâmetros atuais do efeito. Podes criar vários traços em intervalos diferentes ou sobrepostos.
5. Carrega em **Renderizar WAV**. O plugin processa os traços em background e guarda um WAV temporário, com até dois segundos de cauda para efeitos com cauda.
6. Quando aparecer **WAV pronto**, carrega em **Arrastar clip para DAW** e larga o ficheiro na playlist do host. A compatibilidade do gesto de arrasto depende do host.
7. Para trabalhar com um áudio importado, usa **Ficheiro** e **Carregar...**. O ficheiro é somado à entrada e passa pela cadeia normal quando a captura não está armada. A renderização de traços usa o take capturado.

STUTTER, REVERSE e THROW usam o BPM capturado para o intervalo. O WAV renderizado é independente da cadeia em tempo real. A cadeia normal volta a funcionar quando a captura para.

## Presets

Botão **Preset** (menu): presets de fábrica para **todos os 7 efeitos ligados** (Trap Vocal, MAXIMO para ouvir cada efeito, Lo-fi Tape, Init) e presets por efeito (2 por efeito). **Guardar preset actual...** grava em `%APPDATA%\TONECRAFT FX\Presets\*.tcpreset`. Os presets não incluem master, ficheiro importado nem região.

## Áudio importado (WAV, AIFF, FLAC, OGG)

Botão **Carregar...** → o ficheiro é somado à entrada antes da cadeia de efeitos (por isso também funciona no Standalone sem host). Forma de onda real com **zoom** (roda do rato), **scroll** (Shift + roda), **região** (arrastar; duplo clique repõe) e cursor de reprodução. Controlos automatizáveis: Play, Loop, Host Sync (arranca com o transporte do FL Studio) e Gain. O caminho do ficheiro e a região ficam guardados no projecto. Limite: 15 minutos por ficheiro.

Também: **Master Gain**, **BPM** (usado apenas quando o host não fornece tempo, p. ex. no Standalone) e medidores de entrada/saída. O importador de áudio suporta WAV, AIFF, FLAC e OGG, com limite de 15 minutos por ficheiro.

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
  PluginProcessor.*  Passagem seca durante captura, PCM pré-alocado, transporte e estado
  OfflineRenderer.*  Renderização offline de traços para WAV
  Presets.*       Presets de fábrica e do utilizador (via parâmetros)
  TimelineCapture.h  Picos do áudio na linha do tempo do host (sem alocações no áudio)
  FilePlayer.*    Leitura e reprodução do ficheiro importado (sem locks na thread de áudio)
  WaveformView.*  Forma de onda, zoom/scroll e desenho de efeitos por intervalo
  PluginEditor.*  Interface escura gerada a partir dos parâmetros
```

Regras do motor: toda a memória é alocada em `prepareToPlay`; `processBlock` não aloca, não usa locks e não faz I/O; parâmetros lidos por ponteiros atómicos em cache; efeitos desligados não consomem CPU; blocos maiores do que o declarado pelo host são processados em fatias.

## Limitações conhecidas

- Sem oversampling em TAPE/DEMON (pode haver aliasing com drive alto).
- TAPE tem um atraso fixo de ~3 ms (wow/flutter); usar Mix perto de 100 %.
- STUTTER/REVERSE alinham-se ao BPM no arranque do transporte; saltos/loops no host não ressincronizam a meio.
- REVERSE limita o bloco a 4 s.
- A captura só recebe o áudio que já passou pelo canal do Mixer; o VST3 não lê clips futuros da playlist. O take é limitado a 180 segundos e os traços são renderizados offline; o arrasto para o host precisa de validação em cada DAW.
- Saltos e pausas do transporte durante uma captura não criam secções de áudio com lacunas temporais: o take junta os blocos capturados em sequência.
- Os traços sobrepostos são misturados como efeitos independentes. Não há edição avançada de traços nem Undo/Redo.
- Os controlos usam o estilo base do JUCE (dark); o design final vem numa fase posterior.

## Roadmap

1. **Fase 3** – Várias regiões (dividir, duplicar, mover, eliminar), cadeias de efeitos por região, edição não destrutiva, Undo/Redo.
2. **Fase 4** – Oversampling, interface final, optimização de CPU.

## Licença

**AGPL-3.0** (ver `LICENSE`). O JUCE 8 é licenciado em AGPLv3 ou sob licença comercial; distribuir binários sob a opção AGPL obriga a disponibilizar o código-fonte. Se pretenderes distribuir de forma fechada, é necessária uma licença comercial do JUCE.
