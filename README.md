# Baldi's Basics PS3 — Homebrew 3D

Juego homebrew de horror escolar para PlayStation 3 (HEN/CFW), desarrollado en C con PSL1GHT y Tiny3D.

## Funciones

- Pasillo 3D con baldosas, paneles, puertas, luces y anuncios.
- Personaje perseguidor con animación por sprites opcionales.
- Siete cuadernos coleccionables, objetos de resistencia y carrera con R1.
- Temporizador, barra de peligro, pausa, victoria y derrota.
- HUD y tipografía bitmap original.
- Importador de hojas PNG/WebP/BMP/TGA con recorte automático o por cuadrícula.
- Generador de gráficos originales de reserva: personaje de 4 cuadros, cuaderno, fondo, piso y pared.
- Vista previa de sprites y manifiesto JSON.
- Texturas opcionales para personaje, cuadernos, pantalla de título, piso y paredes.
- Compilación automática de PKG y publicación en GitHub Releases.

## Controles DualShock 3

| Botón | Acción |
|---|---|
| START | Empezar / pausar / reanudar |
| CÍRCULO | Volver al menú durante la partida |
| Cruceta arriba | Avanzar |
| Cruceta abajo | Retroceder |
| Cruceta izquierda / derecha | Movimiento lateral |
| R1 + arriba | Correr y gastar resistencia |

## Preparar imágenes

Usá solo imágenes propias o con permiso para incorporarlas y redistribuirlas en el PKG. No pongas archivos de terceros sin autorización.

La carpeta admitida es `assets/import/authorized/`. Ejemplo:

```text
assets/import/authorized/
├── characters/
│   └── teacher.png       # 4 cuadros de animación en una fila
├── items/
│   └── notebook.png      # cuaderno
├── ui/
│   └── title.png         # fondo completo del menú
└── environment/
    ├── floor.png         # textura repetible del piso
    └── wall.png          # textura repetible de las paredes
```

La configuración está en `assets/sprite-config.json`. Por defecto, `teacher.png` se divide como cuadrícula 4x1; los demás archivos son imágenes individuales. Cambiá el valor `grid` si la hoja tiene otra cantidad de columnas/filas. Las imágenes separadas por transparencia también pueden utilizar el modo `auto`.

El importador crea archivos PNG individuales sin modificar los originales y genera:

- `files/USRDIR/assets/generated/manifest.json`
- `files/USRDIR/assets/generated/preview.png`
- Un directorio con los cuadros individuales de cada hoja.

### Probar el importador en Windows

```powershell
py -m pip install -r tools/requirements.txt
py tools/sprite_import.py --config assets/sprite-config.json
```

Revisá `preview.png` para comprobar el orden de los recortes.

### Ubicaciones que usa el juego

- `generated/characters/teacher/teacher_000.png` a `teacher_007.png`: animación.
- `generated/items/notebook/notebook_000.png`: cuaderno.
- `generated/ui/title/title_000.png`: fondo del menú.
- `generated/environment/floor/floor_000.png`: piso.
- `generated/environment/wall/wall_000.png`: paredes.

Si falta una textura autorizada, el workflow crea gráficos originales de reserva. La animación del personaje usa hasta 8 cuadros, repitiéndolos en orden. Piso y pared utilizan repetición de textura para cubrir el pasillo. Los recursos importados tienen prioridad: el generador nunca los pisa.

## Compilar y obtener el PKG

GitHub Actions ejecuta el importador y compila el juego con PSL1GHT/Tiny3D. Si la compilación termina bien, publica automáticamente el PKG en Releases.

[Descargar la última versión](https://github.com/lucasameri2508-byte/Baldi-PS3/releases/latest)

También podés revisar [todas las compilaciones](https://github.com/lucasameri2508-byte/Baldi-PS3/actions).

## Identificador PS3

- APPID: `BALDI0001`
- Content ID: `UP0001-BALDI0001_00-0000000000000000`

La compilación exitosa confirma que se generó el PKG; todavía se debe probar en una PS3 real con HEN.
