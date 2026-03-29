# Yeylen Acosta

Este proyecto integra en una sola aplicación GTK:

- el analizador **léxico**,
- el analizador **sintáctico + semántico**,
- la **tabla de símbolos** visible en la misma interfaz,
- y el traductor bidireccional **C ↔ Python** en tiempo real.

La ventana principal ahora está organizada en una **vista unificada por paneles**: a la izquierda el editor y los resultados del compilador, y a la derecha el traductor en tiempo real.

## Qué incluye

- **Vista unificada** en una sola pantalla
  - Editor principal de código
  - Panel de resultados con pestañas
  - Traductor C ↔ Python visible al mismo tiempo
- Análisis **Léxico**
  - Tabla de tokens
  - Tabla de errores léxicos
- Análisis **Sintáctico + Semántico**
  - Tabla de errores sintácticos
  - Tabla de errores semánticos
  - Vista del AST
  - Tabla de símbolos
  - Resumen textual del análisis
- Traductor **C ↔ Python**
  - Panel izquierdo **C**
  - Panel derecho **Python**
  - Traducción en tiempo real en ambos sentidos
- Búsqueda en el editor de análisis (`Ctrl + F`)
- Ir a línea (`Ctrl + L`)
- Menú de configuración de tema más completo
- Radio de bordes configurable (`0` = esquinas cuadradas)

## Requisitos recomendados en Windows

Compilar desde **MSYS2 MinGW64** con estos paquetes:

```bash
pacman -S --needed mingw-w64-x86_64-gcc \
                  mingw-w64-x86_64-cmake \
                  mingw-w64-x86_64-ninja \
                  mingw-w64-x86_64-gtk3 \
                  mingw-w64-x86_64-flex \
                  mingw-w64-x86_64-bison
```

## Compilación

```bash
rm -rf build
cmake -S . -B build -G Ninja
cmake --build build
```

El ejecutable quedará en:

```bash
build/yeylenproyecto.exe
```

## Uso

1. Abre la aplicación.
2. En la parte superior elige el modo:
   - **Léxico**
   - **Sintáctico + Semántico**
   - **Traducir a Python / C**
3. Para los modos de análisis, escribe o abre un archivo `.c` y pulsa **Analizar**.
4. Para el modo traductor, escribe en cualquiera de los dos paneles:
   - si escribes en **C**, el panel **Python** se actualiza automáticamente;
   - si escribes en **Python**, el panel **C** se actualiza automáticamente.
5. En **Configuración > Tema...** puedes cambiar colores de:
   - ventana,
   - paneles,
   - selector de modo,
   - textos del menú,
   - textos del selector,
   - textos del editor,
   - pestañas,
   - color primario,
   - resaltados.
6. Si quieres botones y paneles sin redondeado, pon el radio en `0`.

## Nota sobre la configuración visual

La aplicación guarda el tema en:

```text
config/ui_tema.ini
```

Si no existe, se crea automáticamente con valores por defecto al guardar la configuración.

## Nota sobre el traductor

El traductor está orientado a ejemplos comunes:

- variables,
- `if / else`,
- `while`,
- `for`,
- funciones,
- `printf`, `scanf`, `print`, `input`,
- `return`, `break`, `continue`.
