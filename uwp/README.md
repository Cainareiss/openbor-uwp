# OpenBOR UWP para Xbox

Adaptación no oficial de OpenBOR 4.0, versión 7533. El desarrollo de Xbox está en la rama `port/uwp-v7533`. La rama `master` conserva la versión original. La biblioteca y los menús del motor están en español. Cada juego aporta sus propios gráficos, fuentes y textos.

## Instalar en Xbox

Abre Device Portal con la consola en modo desarrollador e instala el archivo MSIX x64. Si solicita Microsoft.VCLibs, agrega el archivo de `Dependencies/x64` del paquete de descarga. Cada compilación se firma con un certificado de desarrollo nuevo. Si necesitas reinstalar la aplicación, guarda antes una copia de tus partidas. En Windows puedes usar el certificado público incluido para confiar en el paquete de prueba.

## Añadir juegos

- **Desde Device Portal.** Sube el archivo `.pak` a `LocalState/Paks` y pulsa **Y** en la biblioteca para actualizar. También se busca en la carpeta `Paks` de la versión anterior.
- **Desde un USB.** Coloca el archivo `.pak` en la raíz del dispositivo, en `Paks` o en `OpenBOR/Paks`. Pulsa **X** para abrir el USB y **A** para importar el archivo seleccionado. Cuando vuelvas a «Mis juegos», pulsa **A** para jugar. **B** regresa del USB a la biblioteca.
- Extrae el archivo `.pak` si viene dentro de un ZIP o 7z. El lector admite módulos de menos de 2 GiB. Los scripts y recursos deben ser compatibles con OpenBOR 7533. Los juegos se añaden por separado. La reproducción WebM está desactivada.

## Pantalla y controles

El juego se amplía hasta ocupar la pantalla del televisor manteniendo su proporción. Para estirarlo hasta los bordes, abre las opciones de vídeo del motor y elige «Ajustar a la pantalla».

| Control | Biblioteca | Durante la partida |
| --- | --- | --- |
| Cruceta o palanca izquierda | Seleccionar juego | Moverse |
| A | Jugar o importar | Saltar |
| B | Volver desde el USB | Especial |
| X | Cambiar entre la biblioteca y el USB | Atacar |
| Y | Actualizar | Ataque adicional |
| LB y RB | | Ataques adicionales |
| Menú | | Iniciar o pausar |
| Vista | | Equivale a Esc |

Los ataques dependen del módulo. Puedes cambiar las asignaciones desde «Controles». Con teclado, usa las flechas, Intro, X y F5 en la biblioteca. Las portadas se leen de `data/bgs/title.png`, `.gif` o `.bmp` del juego.

## Compilar

Los cambios en la rama del port activan [GitHub Actions](https://github.com/Cainareiss/openbor-uwp/actions). El flujo de trabajo `.github/workflows/uwp-msix.yml` fija las versiones de las herramientas y dependencias. Compila el motor con ClangCL y Ninja en Windows Server 2022 y compila SDL2 WinRT con MSVC para C++/CX. Publica los diagnósticos de compilación y, tras verificar la firma, el paquete instalable.

Para reproducir la compilación en Windows, instala las herramientas C++ para UWP de Visual Studio 2022 y el SDK de Windows. Sigue los comandos del flujo de trabajo, incluida la revisión de vcpkg y el archivo `uwp/triplets/x64-openbor-uwp.cmake`. Ejecuta `python uwp/generate_assets.py` antes de configurar CMake y `pwsh -File uwp/package.ps1` después de compilar en Release.

[Versión original v7533](https://github.com/DCurrent/openbor/releases/tag/v7533)
