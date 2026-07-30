# Baldi's Basics for PS3

Welcome to the Baldi's Basics for PS3 Source code. If you are looking for Legacy version's Source code, [refer here](https://github.com/AcidPS3-Project/BaldisBasics-PS3).

I have NEVER ever seen any Baldi related games on ANY PlayStation console (Baldi's Basics PLUS does NOT count!). I have only seen the port to PSVita (and it was several years ago). Yeah... still nothing for PS3. So I decided to make this! And since I got normal way to do PS3 games with PSL1GHT, I tried to re-write this game with raylib. Now you can probably see the Legacy version, that was made with GameMaker 1.4.

<!-- screenshot version - alpha 0.0.1 
# Screenshots
[!title screen](screenshots/scrts.png)
[!gameplay 1](screenshots/scrgp1.png)
[!gameplay 2](screenshots/scrgp2.png)
-->
# How to compile

## Preparation
You need a machine running Linux. WSL is supported. (in fact I'm using WSL).

1. Get [PS3DEV](https://github.com/ps3dev/ps3dev) and it's dependencies.
2. Download the source of Python2's latest version, compile it and install it.
3. Before continuing, compile and install [RSXGL](https://github.com/gzorin/RSXGL) with it's dependencies.
4. Compile and install [raylib](https://github.com/nbe1233/raylib-ps3).

## Building
1. Compile the game using `make pkg` command.
2. If you don't know how to repack pkg to include data from USRDIR folder, skip this step.
3. Install PKG in your PS3 system.
4. If you din't repack pkg to include data from USRDIR folder, copy manually USRDIR folder into this path:\
`/dev_hdd0/game/BALDI4PS3/`
5. Play it!

# Additional Notes
<!-- * All screenshots were captured on real PS3 console. -->
* The game's code is AI-Assisted.
* The game is not finished yet.

# Special Thanks
* nbe1233 for helping with raylib installation
* mystman12 for creating original game
* AcidPS3 Discord server for supporting
* And you guys for playing and supporting this project!

<a href="https://github.com/AcidPS3-Project">
	<img src="https://img.shields.io/badge/Powered%20By-AcidPS3%20Project-blue?logo=playstation3" />
</a>