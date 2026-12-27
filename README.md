# Baldi's Basics PS3 — Homebrew 3D

Juego homebrew de horror escolar para PlayStation 3 (HEN/CFW), desarrollado en C con PSL1GHT y Tiny3D.

## Funciones incluidas

- Pasillo 3D con baldosas, paredes, paneles, luces y puertas de aulas.
- Personaje perseguidor con movimiento y dificultad progresiva.
- Siete cuadernos coleccionables y tres objetos de resistencia.
- Carrera con R1, resistencia, temporizador y barra de peligro.
- Menú, pausa, derrota y victoria.
- HUD y tipografía bitmap original.
- Importador de hojas de sprites con recorte automático, vista previa y manifiesto.
- Carga opcional de texturas PNG para el personaje y los cuadernos.
- Compilación automática del PKG y publicación de Releases versionadas.

## Controles DualShock 3

| Botón | Acción |
|---|---|
| START | Empezar / pausar / reanudar |
| CÍRCULO | Volver al menú durante la partida |
| Cruceta arriba | Avanzar |
| Cruceta abajo | Retroceder |
| Cruceta izquierda / derecha | Movimiento lateral |
| R1 + arriba | Correr y gastar resistencia |

## Importar y recortar imágenes

El importador solo procesa imágenes que pongas en `assets/import/authorized/`. No procesa los archivos de referencia guardados en `assets/import/`.

Ejemplo de nombres recomendados:

```text
assets/import/authorized/
├── characters/
│   └── baldi.png
└── items/
    └── notebook.png
```

1. Coloca PNG/WebP/BMP/TGA propios o con permiso para usarlos y redistribuirlos.
2. El modo automático separa elementos visibles que estén separados por transparencia.
3. Para hojas apretadas en una cuadrícula, usa el modo grid localmente:

```bash
python -m pip install -r tools/requirements.txt
python tools/sprite_import.py --input assets/import/authorized --output files/USRDIR/assets/generated --mode grid --grid 4x2
```

4. Revisa `files/USRDIR/assets/generated/preview.png` y `manifest.json`.
5. Para el personaje, el juego busca el primer cuadro en `generated/characters/baldi/baldi_000.png`.
6. Para los cuadernos, busca `generated/items/notebook/notebook_000.png`.

El modo automático conserva el orden de lectura (arriba a abajo y de izquierda a derecha). Si una hoja tiene cuadros sin espacio transparente entre ellos, usa `--mode grid` con el número correcto de columnas y filas. Los originales nunca se modifican.

### Cómo funciona la carga en PS3

El PKG copia las imágenes preparadas a `/USRDIR/assets/generated/`. En ejecución, Tiny3D/PNGDEC intenta cargar los dos nombres anteriores. Si el archivo no existe o no se puede decodificar, el juego usa su dibujo geométrico de reserva. La primera imagen de cada hoja es la que se muestra por ahora; la reproducción de animaciones por varios cuadros todavía queda pendiente.

## Compilar

Requiere Docker y el entorno PSL1GHT/Tiny3D:

```bash
docker run --rm -v "$PWD:/src" -w /src flipacholas/ps3devextra:latest make clean pkg
```

GitHub Actions ejecuta el importador, compila el juego, sube el PKG como artefacto y crea una Release si la compilación termina correctamente.

## Descargar el PKG final

Abrí la pestaña **Releases** del repositorio y descargá `BaldisBasicsPS3.pkg` de la versión más reciente:

https://github.com/lucasameri2508-byte/Baldi-PS3/releases/latest

También queda disponible como artefacto de cada ejecución de GitHub Actions.

## Identificador PS3

- Nombre: Baldi's Basics PS3
- APPID: `BALDI0001`
- Content ID: `UP0001-BALDI0001_00-0000000000000000`

## Recursos y licencias

El código, la tipografía y la geometría de reserva son originales del proyecto. El importador y el sistema de texturas están preparados para recursos propios o con licencia que permita su uso y redistribución. No se empaquetan automáticamente los archivos de referencia guardados fuera de `assets/import/authorized/`.

Una compilación correcta confirma que el PKG fue generado; todavía hace falta probarlo en una PS3 real con HEN.
