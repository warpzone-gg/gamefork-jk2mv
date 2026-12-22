JK2 Warpzone
============

Star Wars Jedi Knight II: Jedi Outcast multiplayer on the JK2MV engine, with
online play through Warpzone and the Bookends game mode.

You need your own copy of Jedi Knight II: Jedi Outcast (Steam or GOG). The game
reads assets0.pk3, assets1.pk3, assets2.pk3 and assets5.pk3 from its GameData/base
folder; the Warpzone launcher finds it, otherwise the usual Steam folders are
searched. No game data is included.

macOS: the app is signed ad hoc, not notarized. Installed by the Warpzone
launcher it starts directly; a downloaded copy needs right-click -> Open the
first time (macOS 15: System Settings -> Privacy & Security -> Open Anyway).

Bookends
--------
Every player plays their own rounds:
- The first kill of your round must be a human player.
- The kill that reaches the round target (5 points) must be a human player too.
  Kills in between may be bots.
- Every kill is +1 point, every death -1 point.
- A first or final kill on a bot, or falling to -3 points, loses the round;
  reaching the target with a human kill wins it. Either way your next round
  starts at once. The scoreboard counts the rounds you have won.

Online
------
Host from the Warpzone launcher, or type in the console (~):
  wz_host [map]        open a room and start a Bookends game (bots fill up)
  wz_join <code>       join a room by its code
  wz_rooms             list open rooms
  wz_leave             leave the room

Switching games
---------------
SWITCH GAME in the in-game menu (Esc) or in the WARPZONE menu lists your other
Warpzone games (console: wz_warpmenu, or wz_warp <game id>). The other game loads
in the background while you play on and takes over when it is ready; this game
keeps the map, the bots and everybody's score for the next time. Online, the
host switches everybody.

Licences: JK2MV and MVSDK are GPLv2 (see licenses/). libwarpzone is MIT/Apache-2.0.
Not affiliated with or endorsed by Lucasfilm, LucasArts, Disney, Raven Software,
Activision or the JK2MV developers.
