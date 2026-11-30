# Pro Evolution Soccer 4 for Android

Port não oficial para Android (arm64) da versão original de **Xbox** do *Pro Evolution Soccer 4*, feito com o SDK
[XboxXBE-Recomp](https://github.com/TGP482/XboxXBE-Recomp). O código x86 do `default.xbe` é recompilado estaticamente
para C++ no PC e depois compilado para Android junto com o runtime do SDK e o host Android deste repositório. O
desenho passa por Vulkan; janela, controles e áudio, por SDL3. **Não há emulador.**

*An unofficial Android (arm64) port of the original Xbox version of Pro Evolution Soccer 4, statically recompiled with
XboxXBE-Recomp, based on [PES5-Android](https://github.com/datfooldive/PES5-Android). No emulator, no game files
included.*

> [!IMPORTANT]
> Este projeto **não inclui nenhum arquivo do jogo**. Você precisa usar os arquivos da sua própria cópia original do
> PES 4 de Xbox para instalar ou compilar.

## Situação

Em desenvolvimento, mas jogável: menus e partidas funcionam. Testado num **Anbernic RG VITA** (Unisoc T618,
Mali-G52, Android 12).

O projeto partiu do [PES5-Android](https://github.com/datfooldive/PES5-Android). O que mudou para o PES 4:

- `config/game.toml` gerado para o XBE do PES 4 (XDK 5849), com correções feitas à mão, entre elas o
  `D3DDevice_RunPushBuffer` (0x3A0A40), cuja falta derrubava o jogo ao entrar numa partida.
- Altura e distância da câmera (`src/game/camera.cpp`) e velocidade do jogo (`src/game/speed.cpp`) portadas: cada
  função e endereço foi encontrado no PES 4 pelos bytes e pelo grafo de chamadas, não copiado do PES5.
- Pacote `com.pes4.android`, pasta `PES4`, nome "PES4 Android", log `pes4`.

## Versão do jogo

Feito para o **Pro Evolution Soccer 4 (Europa)** de Xbox, title id `0x4B4E0022`. O `default.xbe` testado tem SHA-1
`f50039b014b608cc856149fa4ecc66503c471682`. Outras versões (outra região, Winning Eleven 8) têm outros endereços e
provavelmente não funcionam sem um `game.toml` próprio.

## Instalação

Android 10 (API 29) ou mais novo, arm64, com driver **Vulkan 1.1** ou mais novo.

1. Instale o APK.
2. Abra o **PES4 Android** e permita o **acesso a todos os arquivos** quando ele pedir.
3. Copie o jogo para `/storage/emulated/0/PES4` (ou uma pasta `PES4` na raiz do cartão SD): o `default.xbe` com os
   arquivos de dados ao lado, ou a imagem do disco (`.iso`). A pasta
   `Android/data/com.pes4.android/files/assets` também funciona.

Os saves (`hdd`) ficam na pasta do jogo, então desinstalar o app não apaga o progresso. Os logs vão para o logcat:
`adb logcat -s pes4`.

## Controles e ajustes

- Controle físico funciona como o do Xbox, com vibração. Com um controle conectado, os botões na tela somem.
- Botões na tela com o layout do controle do Xbox (A passe, B cruzamento, X chute, Y enfiada, gatilhos para trocar de
  jogador e correr). Eles podem ser movidos e redimensionados em **Move controls**.
- A **engrenagem** no topo abre o painel de ajustes: resolução, anti-aliasing, filtro anisotrópico, sincronia vertical,
  limite de FPS, proporção da tela, **altura e distância da câmera**, **velocidade do jogo** (10 a 200%), contador de
  FPS e opacidade dos controles.

## Compilação

A recompilação roda em Linux (ou WSL). Requisitos: clang, cmake, ninja, git, Android SDK com NDK `30.0.16138531` e
CMake `3.22.1`, Java 17 a 21.

1. Coloque o `default.xbe` (ou a `.iso` com ele extraído ao lado) em `assets/`.
2. Rode `./build.sh`. Sem `generated/game`, ele compila o recompilador e recompila o `default.xbe`; depois gera
   `app/build/outputs/apk/release/app-release.apk` com o Gradle.
3. Instale: `adb install -r app/build/outputs/apk/release/app-release.apk`.

A primeira compilação nativa compila 256 partes de código recompilado para arm64 e pode levar bastante tempo.

O ícone deste repositório é genérico; nenhuma arte da Konami é distribuída aqui.

## Estrutura

| caminho | |
| --- | --- |
| `native/` | host Android: janela SDL, loop, renderer Vulkan, controles na tela, ponte de ajustes, busca dos arquivos do jogo |
| `src/` | código do jogo no host: opções, contador de FPS, câmera e velocidade (`src/game/`) |
| `sdk/` | XboxXBE-Recomp com as mudanças para Android (licença MIT, em `sdk/LICENSE`) |
| `config/game.toml` | entrada do recompilador para o XBE do PES 4 |
| `app/` | módulo Gradle: activity, painel de ajustes, editor de layout, ícone |
| `tools/host/` | o recompilador como ferramenta de PC, compilado pelo `build.sh` |

## Créditos

- [datfooldive](https://github.com/datfooldive) pelo [PES5-Android](https://github.com/datfooldive/PES5-Android), base
  deste projeto, e pelos hosts Android de [Black-Android](https://github.com/datfooldive/Black-Android),
  [DW5-Android](https://github.com/datfooldive/DW5-Android) e
  [Warriors-Android](https://github.com/datfooldive/The-Warriors-Android).
- [TGP482](https://github.com/TGP482) pelo [XboxXBE-Recomp](https://github.com/TGP482/XboxXBE-Recomp), o recompilador e
  runtime sobre o qual o port é feito.
- [SDL](https://github.com/libsdl-org/SDL), [glslang](https://github.com/KhronosGroup/glslang),
  [toml++](https://github.com/marzer/tomlplusplus), [Dear ImGui](https://github.com/ocornut/imgui) e
  [VulkanMemoryAllocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator).

Pro Evolution Soccer 4 é © 2004 Konami. Este projeto não tem ligação com a Konami nem é endossado por ela.
