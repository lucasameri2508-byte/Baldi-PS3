# Baldi's Basics PS3 — Homebrew 3D

Juego homebrew de horror escolar para PlayStation 3 (HEN/CFW), desarrollado en C con PSL1GHT y Tiny3D.

## Funciones

- Escuela 3D con tres sectores decorados: aulas, biblioteca y cafetería.
- Tres personajes originales con comportamientos diferentes: un perseguidor, un vigilante que patrulla entre carriles y una criatura de papel atraída por la carrera.
- Tres habitaciones con entrada e interiores propios: aula, biblioteca y cafetería; se pueden recorrer y tienen recompensas únicas.
- Guardado automático y carga de progreso desde el menú con SELECT.
- Música ambiental original sintetizada en tiempo real, además de efectos de sonido.
- Siete cuadernos; cada uno abre una pregunta matemática de opción múltiple.
- Tres errores permitidos antes de perder la partida.
- Tres objetos con efectos diferentes: recuperar resistencia, retrasar a los perseguidores y sumar tiempo.
- Mapa escolar que se abre con TRIÁNGULO.
- Efectos de sonido originales sintetizados en tiempo real usando la biblioteca de audio de PSL1GHT.
- Temporizador, barra de peligro, resistencia, pausa, victoria y derrota.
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
| CÍRCULO | Volver al menú |
| Cruceta arriba / abajo | Avanzar / retroceder |
| Cruceta izquierda / derecha | Movimiento lateral; elegir respuesta en preguntas |
| R1 + arriba | Correr y gastar resistencia |
| TRIÁNGULO | Abrir / cerrar el mapa |
| CRUZ | Entrar en habitaciones, recoger recompensas y confirmar respuestas |
| SELECT (menú) | Cargar la partida guardada |
| CÍRCULO (habitación) | Volver al pasillo |

## Preparar imágenes

Usá solo imágenes propias o con permiso para incorporarlas y redistribuirlas en el PKG. No pongas archivos de terceros sin autorización.

La carpeta admitida es `assets/import/authorized/`. Ejemplo:

```text
assets/import/authorized/
├── characters/
│   ├── teacher.png       # 4-8 cuadros de animación en una fila
│   ├── monitor.png       # 4 cuadros del vigilante
│   └── keeper.png        # 4 cuadros de la criatura de papel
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

- `generated/characters/teacher/teacher_000.png` a `teacher_007.png`: animación del perseguidor principal.
- `generated/characters/monitor/monitor_000.png` a `monitor_003.png`: animación del vigilante patrullero.
- `generated/characters/keeper/keeper_000.png` a `keeper_003.png`: animación de la criatura de papel.
- `generated/items/notebook/notebook_000.png`: cuaderno.
- `generated/ui/title/title_000.png`: fondo del menú.
- `generated/environment/floor/floor_000.png`: piso.
- `generated/environment/wall/wall_000.png`: paredes.

Si falta una textura autorizada, el workflow crea gráficos originales de reserva. El perseguidor principal usa hasta 8 cuadros; el vigilante y la criatura de papel usan hasta 4 cada uno, repitiéndolos en orden. Piso y pared utilizan repetición de textura para cubrir los pasillos. Los recursos importados tienen prioridad: el generador nunca los pisa.

## Compilar y obtener el PKG

GitHub Actions ejecuta el importador y compila el juego con PSL1GHT/Tiny3D. Si la compilación termina bien, publica automáticamente el PKG en Releases.

[Descargar la última versión](https://github.com/lucasameri2508-byte/Baldi-PS3/releases/latest)

También podés revisar [todas las compilaciones](https://github.com/lucasameri2508-byte/Baldi-PS3/actions).

## Identificador PS3

- APPID: `BALDI0001`
- Content ID: `UP0001-BALDI0001_00-0000000000000000`

La compilación y la validación automatizada comprueban la generación del PKG y de los recursos gráficos. El colegio incluye tres interiores explorables; el guardado utiliza almacenamiento local de la PS3. La prueba final de estabilidad, controles, audio y guardado debe hacerse en una PS3 física con HEN.
