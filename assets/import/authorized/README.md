# Importación de sprites autorizados

Colocá aquí únicamente imágenes creadas por vos o que tengas permiso expreso para utilizar y redistribuir dentro del PKG.

Usá estos nombres para que el juego las reconozca automáticamente:

```text
characters/teacher.png
items/notebook.png
ui/title.png
environment/floor.png
environment/wall.png
```

- `teacher.png`: hoja de 4 cuadros horizontales (4x1); admite hasta 8 cuadros.
- `monitor.png`: hoja de 4 cuadros horizontales (4x1) para el vigilante.
- `keeper.png`: hoja de 4 cuadros horizontales (4x1) para la criatura de papel.
- `notebook.png`: una imagen con transparencia.
- `title.png`: fondo del menú, preferentemente 848x512.
- `floor.png`: textura cuadrada o repetible para el piso.
- `wall.png`: textura repetible para las paredes.

Podés ajustar cada modo y cuadrícula en `assets/sprite-config.json`. El importador crea una vista previa y archivos individuales en `files/USRDIR/assets/generated/`; no altera tus originales.

Si no agregás imágenes, el juego sigue usando sus gráficos geométricos de reserva.
