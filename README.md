# Baldi's Basics PS3

Proyecto homebrew 3D para PlayStation 3 (HEN/CFW), desarrollado en C con PSL1GHT y Tiny3D.

> Esta es una reconstrucción nueva del repositorio. El prototipo inicial usa geometría 3D creada por código; no incluye recursos extraídos del juego original.

## Estado

- [x] Estructura limpia del proyecto.
- [x] Makefile PSL1GHT con objetivo `make pkg`.
- [x] Prototipo 3D inicial: pasillo, aulas, puertas y perseguidor geométrico.
- [x] Controles básicos DualShock 3.
- [x] Flujo de GitHub Actions para compilar y publicar el PKG como artefacto.
- [ ] Modelos, texturas, sonidos y animaciones definitivos.
- [ ] Cuadernos, preguntas y sistema completo de juego.
- [ ] Prueba en hardware PS3 HEN.

## Compilar

Se recomienda Linux o WSL con Docker instalado.

```bash
docker run --rm -v "$PWD:/src" -w /src flipacholas/ps3devextra:latest make pkg
```

El paquete generado se publica también en GitHub Actions al ejecutar el workflow **Build PS3 PKG**.

## Controles iniciales

- Stick izquierdo / cruceta: desplazamiento lateral y avance.
- START: iniciar desde el menú.
- CÍRCULO: volver al menú.

## Identificador

- Nombre: Baldi's Basics PS3
- APPID: BALDI0001
- Content ID: UP0001-BALDI0001_00-0000000000000000

## Licencias y recursos

El código de este proyecto se desarrolla de forma independiente. Los personajes, gráficos, sonidos y marcas del juego original pertenecen a sus respectivos titulares. Se incorporarán únicamente recursos propios o con licencia compatible.
