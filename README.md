# Baldi's Basics PS3 — Homebrew 3D

Proyecto independiente de horror escolar en 3D para PlayStation 3 (HEN/CFW), realizado en C con PSL1GHT y Tiny3D.

## Estado actual

- [x] Compilación automática del PKG mediante GitHub Actions.
- [x] Pasillo 3D con piso en patrón de baldosas, paneles, luces y techo.
- [x] Puertas, ventanas, marcos, tablones de anuncios y detalles de aula.
- [x] Personaje perseguidor de geometría original con movimiento animado.
- [x] Siete cuadernos coleccionables.
- [x] Tres objetos de energía para recuperar resistencia.
- [x] Resistencia y carrera con R1.
- [x] Temporizador de partida y medidor de peligro.
- [x] HUD con tipografía bitmap propia.
- [x] Menú, pausa, derrota y victoria.
- [x] Controles con DualShock 3.
- [ ] Texturas de imagen, sonidos y animaciones avanzadas.
- [ ] Pruebas en una PS3 física.

## Controles

| Botón | Acción |
|---|---|
| START | Empezar / pausar / reanudar |
| CÍRCULO | Volver al menú |
| Cruceta arriba | Avanzar |
| Cruceta abajo | Retroceder |
| Cruceta izquierda / derecha | Moverse lateralmente |
| R1 + arriba | Correr usando resistencia |

## Compilación

El proyecto usa el contenedor de desarrollo PSL1GHT/Tiny3D:

```bash
docker run --rm -v "$PWD:/src" -w /src flipacholas/ps3devextra:latest make clean pkg
```

También se compila automáticamente al hacer un push a `main`. El archivo PKG se publica en el artefacto **BaldisBasicsPS3-PKG** dentro de GitHub Actions.

## Recursos y autoría

El código, la tipografía bitmap y la geometría de esta versión se generan para este proyecto. No se extraen ni redistribuyen sprites, texturas, sonidos o modelos del juego original. Los recursos de terceros solo se podrán incorporar cuando exista una licencia o autorización que permita su uso y redistribución.

## Identificador PS3

- Nombre: Baldi's Basics PS3
- APPID: `BALDI0001`
- Content ID: `UP0001-BALDI0001_00-0000000000000000`

La compilación exitosa no sustituye la prueba en hardware real; todavía hay que verificar el funcionamiento en una PS3 con HEN.
