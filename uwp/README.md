# OpenBOR UWP / Xbox — experimental port

Based on the latest official stable release, OpenBOR 4.0 build 7533,
tag `v7533` (`5c8261444de6b61f8e2ce6e79e3d86a2949e55bd`). The fork's
`master` preserves upstream; development happens on `port/uwp-v7533`.
This is an unofficial port, not an OpenBOR Team release.

## Status

The Xbox launcher is a widescreen SDL library with gamepad navigation, title artwork,
USB import and archive diagnostics. The engine uses a Unicode path to the selected local PAK
during both startup and cached reads. Xbox hardware validation is pending.
WebM playback remains disabled. No game PAKs are bundled.

## Jogar no Xbox

- **Device Portal** — envie o arquivo de jogo extraído (extensão `.pak`) para
  **LocalState/Paks** do aplicativo. Abra a biblioteca ou aperte **Y** para atualizar.
  A pasta `Paks` da versão anterior também é pesquisada.
- **USB** — coloque o PAK na raiz do dispositivo, em `Paks` ou em `OpenBOR/Paks`.
  Pressione **X**, selecione o jogo e use **A** para copiar e verificar. Quando a biblioteca
  local reaparecer, pressione **A** para jogar. A cópia exige espaço livre no console.
- Use o direcional ou analógico esquerdo para navegar. No teclado, use as setas, Enter,
  X e F5. A capa vem de `data/bgs/title.png`, `.gif` ou `.bmp` quando disponível.
- O leitor do build 7533 suporta módulos OpenBOR com menos de 2 GiB. Compatibilidade
  de scripts e recursos depende da versão de OpenBOR exigida pelo jogo.

## Imagem e controle durante o jogo

O jogo usa a saída inteira do renderizador da TV. A proporção do módulo é
preservada por padrão. A opção de esticar a imagem nas configurações de vídeo
preenche também as laterais. A resolução interna continua sendo a do módulo.

A biblioteca e o motor compartilham a leitura dos controles. O direcional e o
analógico esquerdo movem, X ataca, A pula, B usa o especial e Menu inicia ou
pausa. Y, LB e RB acionam os ataques adicionais quando o módulo os oferece.
View funciona como Esc. O menu de controles permite reconfigurar os botões.

## Automated build

Workflow: `.github/workflows/uwp-msix.yml`. Pushes to `port/uwp-v7533`
trigger it. See https://github.com/Cainareiss/openbor-uwp/actions.
The Windows runner uses Visual Studio 2022, its UWP C++ tools and Windows SDK.
The engine uses ClangCL with Ninja for legacy C compatibility (Visual Studio's
ClangCL UWP project toolset is unavailable on the runner); SDL2 WinRT dependencies
use MSVC because SDL requires C++/CX. Linux is used to edit and orchestrate,
not to pretend the Windows SDK is installed locally.

The diagnostic artifact is uploaded even on failure. The MSIX artifact is
only uploaded if compilation, packaging and signature verification succeed.

## Testing a successful artifact

Use an Xbox in Developer Mode, upload the MSIX through Device Portal and
provide the included x64 VCLibs dependency when needed. On Windows, trust
the included public test certificate before sideloading. This is a test
identity, not a Store certificate. A new disposable signing certificate is
created on every run, so cross-build in-place updates are not guaranteed.
Back up saves before reinstalling. Never distribute a private signing key.

## Local Windows reproduction

Reproduce the exact commands from the workflow, using its pinned vcpkg commit
and `uwp/triplets/x64-openbor-uwp.cmake`. Run `python uwp/generate_assets.py`
before configuring and `pwsh -File uwp/package.ps1` after linking Release.
Both steps fail instead of emitting a placeholder MSIX when prerequisites
are absent.
