# Configuración de hojas de sprites

El archivo `assets/sprite-config.json` asigna un modo de recorte por cada archivo, con rutas relativas a `assets/import/authorized/`.

| Archivo de entrada | Modo | Uso |
|---|---|---|
| `characters/teacher.png` | `grid 4x1` | Animación del profesor |
| `items/notebook.png` | `single` | Cuaderno |
| `ui/title.png` | `single` | Fondo de menú |
| `environment/floor.png` | `single` | Piso repetible |
| `environment/wall.png` | `single` | Pared repetible |

Para una hoja diferente, modificá la cuadrícula. Por ejemplo `4x2` significa cuatro columnas y dos filas. El modo `auto` separa elementos que tengan píxeles transparentes entre sí.
