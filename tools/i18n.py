#!/usr/bin/env python3
# JK2 Warpzone's own UI text in six languages -> assets/wz/i18n/<lang>.ftl (Project Fluent,
# read by the engine through the kit's wz_i18n_*). The engine finds a string by its
# English text (menus, status lines), so English must stay exactly as in the code and
# the menu files. printf placeholders (%s, %i) keep their order in every language.
# Run: python3 tools/i18n.py   (then scripts/gen-font.py for the Cyrillic/Chinese atlas)
import os, re, sys

LANGS = ["en", "de", "fr", "es", "zh-Hans", "ru"]

# (en, de, fr, es, zh-Hans, ru)
T = [
# --- WARPZONE menu
("WARPZONE ONLINE", "WARPZONE ONLINE", "WARPZONE EN LIGNE", "WARPZONE EN LÍNEA", "WARPZONE 联机", "WARPZONE ОНЛАЙН"),
("PLAYER:", "SPIELER:", "JOUEUR :", "JUGADOR:", "玩家：", "ИГРОК:"),
("PLAYER", "SPIELER", "JOUEUR", "JUGADOR", "玩家", "ИГРОК"),
("HOST A GAME", "SPIEL ERÖFFNEN", "HÉBERGER UNE PARTIE", "CREAR PARTIDA", "创建游戏", "СОЗДАТЬ ИГРУ"),
("HOST", "ERÖFFNEN", "HÉBERGER", "CREAR", "创建", "СОЗДАТЬ"),
("JOIN A GAME", "SPIEL BEITRETEN", "REJOINDRE UNE PARTIE", "UNIRSE A UNA PARTIDA", "加入游戏", "ПРИСОЕДИНИТЬСЯ"),
("JOIN ANY ROOM", "BELIEBIGEM RAUM BEITRETEN", "REJOINDRE UN SALON", "UNIRSE A CUALQUIER SALA", "加入任意房间", "ЛЮБАЯ КОМНАТА"),
("JOIN BY CODE", "PER CODE BEITRETEN", "REJOINDRE PAR CODE", "UNIRSE CON CÓDIGO", "用代码加入", "ВОЙТИ ПО КОДУ"),
("Mode:", "Modus:", "Mode :", "Modo:", "模式：", "Режим:"),
("Map:", "Karte:", "Carte :", "Mapa:", "地图：", "Карта:"),
("Bots:", "Bots:", "Bots :", "Bots:", "机器人：", "Боты:"),
("Room:", "Raum:", "Salon :", "Sala:", "房间：", "Комната:"),
("On this screen:", "An diesem Bildschirm:", "Sur cet écran :", "En esta pantalla:", "本屏幕玩家：", "На этом экране:"),
("1 player", "1 Spieler", "1 joueur", "1 jugador", "1 名玩家", "1 игрок"),
("2 players", "2 Spieler", "2 joueurs", "2 jugadores", "2 名玩家", "2 игрока"),
("3 players", "3 Spieler", "3 joueurs", "3 jugadores", "3 名玩家", "3 игрока"),
("4 players", "4 Spieler", "4 joueurs", "4 jugadores", "4 名玩家", "4 игрока"),
("Split screen: up to four players here, one controller each (START on another controller joins in).", "Geteilter Bildschirm: bis zu vier Spieler hier, jeder mit einem Controller (START auf einem weiteren Controller steigt ein).", "Écran partagé : jusqu'à quatre joueurs ici, une manette chacun (START sur une autre manette pour rejoindre).", "Pantalla dividida: hasta cuatro jugadores aquí, un mando cada uno (START en otro mando para unirse).", "分屏：最多四名玩家，每人一个手柄（在另一个手柄上按 START 即可加入）。", "Разделённый экран: до четырёх игроков, у каждого свой геймпад (START на другом геймпаде — присоединиться)."),
("Player", "Spieler", "Joueur", "Jugador", "玩家", "Игрок"),
("Player %i joins", "Spieler %i steigt ein", "Le joueur %i rejoint la partie", "El jugador %i se une", "玩家 %i 加入", "Игрок %i присоединяется"),
("Joining...", "Steigt ein ...", "Arrivée ...", "Uniéndose...", "正在加入……", "Подключение..."),
("Another player?", "Noch ein Spieler?", "Un autre joueur ?", "¿Otro jugador?", "再来一名玩家？", "Ещё игрок?"),
("Press START to join", "START drücken zum Einsteigen", "Appuie sur START pour rejoindre", "Pulsa START para unirte", "按 START 加入", "Нажмите START, чтобы присоединиться"),
("Room code:", "Raumcode:", "Code du salon :", "Código de sala:", "房间代码：", "Код комнаты:"),
("Bookends target:", "Bookends-Ziel:", "Objectif Bookends :", "Meta de Bookends:", "Bookends 目标：", "Цель Bookends:"),
("Players with AI:", "Spieler mit KI:", "Joueurs avec IA :", "Jugadores con IA:", "含 AI 的玩家数：", "Игроков с ИИ:"),
("Bookends", "Bookends", "Bookends", "Bookends", "Bookends", "Bookends"),
("Free For All", "Jeder gegen jeden", "Chacun pour soi", "Todos contra todos", "混战", "Каждый за себя"),
("Public", "Öffentlich", "Public", "Pública", "公开", "Открытая"),
("Code only", "Nur mit Code", "Code seulement", "Solo con código", "仅限代码", "Только по коду"),
("Friends", "Freunde", "Amis", "Amigos", "好友", "Друзья"),
("Bookends: your first and final kill must be a human, bots in between.", "Bookends: Dein erster und letzter Abschuss muss ein Mensch sein, dazwischen Bots.", "Bookends : ta première et ta dernière victime doivent être humaines, des bots entre les deux.", "Bookends: tu primera y última baja deben ser humanas, bots entre medias.", "Bookends：第一个和最后一个击杀必须是真人，中间可以是机器人。", "Bookends: первое и последнее убийство — человек, между ними боты."),
("The map the game starts on.", "Die Karte, auf der das Spiel beginnt.", "La carte où la partie commence.", "El mapa en el que empieza la partida.", "游戏开始时的地图。", "Карта, с которой начинается игра."),
("How many players the game fills up with bots.", "Bis zu wie vielen Spielern das Spiel mit Bots auffüllt.", "Nombre de joueurs complété par des bots.", "Cuántos jugadores se completan con bots.", "用机器人补足到多少名玩家。", "До скольких игроков добавлять ботов."),
("Points that win a Bookends round.", "Punkte, die eine Bookends-Runde gewinnen.", "Points pour gagner une manche Bookends.", "Puntos para ganar una ronda de Bookends.", "赢得一轮 Bookends 所需的分数。", "Очки для победы в раунде Bookends."),
("Public rooms are listed in the Warpzone launcher; unlisted rooms need the code.", "Öffentliche Räume stehen im Warpzone-Launcher; andere brauchen den Code.", "Les salons publics apparaissent dans le lanceur Warpzone ; les autres demandent le code.", "Las salas públicas aparecen en el lanzador de Warpzone; las demás necesitan el código.", "公开房间会显示在 Warpzone 启动器中；其他房间需要代码。", "Открытые комнаты видны в лаунчере Warpzone; для остальных нужен код."),
("Start the game and open a Warpzone room.", "Spiel starten und einen Warpzone-Raum öffnen.", "Lancer la partie et ouvrir un salon Warpzone.", "Iniciar la partida y abrir una sala de Warpzone.", "开始游戏并开启一个 Warpzone 房间。", "Начать игру и открыть комнату Warpzone."),
("Join an open room from the Warpzone room list.", "Einem offenen Raum aus der Warpzone-Liste beitreten.", "Rejoindre un salon ouvert de la liste Warpzone.", "Unirse a una sala abierta de la lista de Warpzone.", "从 Warpzone 房间列表加入一个开放房间。", "Войти в открытую комнату из списка Warpzone."),
("The code the host sees (six letters and digits).", "Der Code, den der Gastgeber sieht (sechs Zeichen).", "Le code affiché chez l'hôte (six caractères).", "El código que ve el anfitrión (seis caracteres).", "房主看到的代码（六位字母和数字）。", "Код, который видит хозяин (шесть знаков)."),
("Join the room with this code.", "Dem Raum mit diesem Code beitreten.", "Rejoindre le salon avec ce code.", "Unirse a la sala con este código.", "用这个代码加入房间。", "Войти в комнату с этим кодом."),
("Play as the next Warpzone account on this machine (its own options and keys).", "Als nächstes Warpzone-Konto dieses Rechners spielen (mit eigenen Optionen und Tasten).", "Jouer avec le compte Warpzone suivant de cet ordinateur (ses options et touches).", "Jugar con la siguiente cuenta de Warpzone de este equipo (sus opciones y teclas).", "切换到本机的下一个 Warpzone 账户（有自己的设置和按键）。", "Играть за следующую учётную запись Warpzone на этом компьютере (свои настройки и клавиши)."),
("Back to the main menu.", "Zurück zum Hauptmenü.", "Retour au menu principal.", "Volver al menú principal.", "返回主菜单。", "Назад в главное меню."),
("Play online with friends and bots through Warpzone.", "Online mit Freunden und Bots über Warpzone spielen.", "Jouer en ligne avec des amis et des bots via Warpzone.", "Jugar en línea con amigos y bots a través de Warpzone.", "通过 Warpzone 与好友和机器人联机。", "Играть онлайн с друзьями и ботами через Warpzone."),
("BACK", "ZURÜCK", "RETOUR", "VOLVER", "返回", "НАЗАД"),
("SWITCH GAME", "SPIEL WECHSELN", "CHANGER DE JEU", "CAMBIAR DE JUEGO", "切换游戏", "СМЕНИТЬ ИГРУ"),
("Warp to another Warpzone game.", "Zu einem anderen Warpzone-Spiel wechseln.", "Passer à un autre jeu Warpzone.", "Saltar a otro juego de Warpzone.", "跃迁到另一个 Warpzone 游戏。", "Перейти в другую игру Warpzone."),
("Warp everybody to another Warpzone game.", "Alle zu einem anderen Warpzone-Spiel mitnehmen.", "Emmener tout le monde dans un autre jeu Warpzone.", "Llevar a todos a otro juego de Warpzone.", "带所有人跃迁到另一个 Warpzone 游戏。", "Перевести всех в другую игру Warpzone."),
("Warpzone: switch everybody to another game without a break.", "Warpzone: alle ohne Pause in ein anderes Spiel wechseln.", "Warpzone : passer tous ensemble à un autre jeu sans interruption.", "Warpzone: cambiar a todos a otro juego sin pausa.", "Warpzone：所有人无缝切换到另一个游戏。", "Warpzone: перейти всем в другую игру без перерыва."),
("Switch everybody to this game. It loads in the background; you play on until it is ready.", "Alle in dieses Spiel wechseln. Es lädt im Hintergrund; ihr spielt weiter, bis es bereit ist.", "Passer tous à ce jeu. Il se charge en arrière-plan ; vous jouez jusqu'à ce qu'il soit prêt.", "Cambiar a todos a este juego. Carga en segundo plano; seguís jugando hasta que esté listo.", "所有人切换到这个游戏。它在后台加载，准备好之前你们继续玩。", "Перевести всех в эту игру. Она загружается в фоне; играйте, пока она не готова."),
("Show more games.", "Weitere Spiele zeigen.", "Afficher d'autres jeux.", "Mostrar más juegos.", "显示更多游戏。", "Показать ещё игры."),
("Show the games before these.", "Die Spiele davor zeigen.", "Afficher les jeux précédents.", "Mostrar los juegos anteriores.", "显示前面的游戏。", "Показать предыдущие игры."),
("PREVIOUS", "ZURÜCK", "PRÉCÉDENTS", "ANTERIORES", "上一页", "НАЗАД"),
("MORE GAMES", "WEITERE SPIELE", "PLUS DE JEUX", "MÁS JUEGOS", "更多游戏", "ЕЩЁ ИГРЫ"),
# --- warp menu
("WARP", "WARP", "WARP", "WARP", "跃迁", "WARP"),
("CHANGE MODE", "MODUS ÄNDERN", "CHANGER DE MODE", "CAMBIAR MODO", "更改模式", "СМЕНИТЬ РЕЖИМ"),
("Only the host changes the mode.", "Nur der Gastgeber ändert den Modus.", "Seul l'hôte change le mode.", "Solo el anfitrión cambia el modo.", "只有房主可以更改模式。", "Режим меняет только хозяин."),
("A new game starts: scores begin again.", "Ein neues Spiel beginnt: Punkte fangen neu an.", "Une nouvelle partie commence : les scores repartent de zéro.", "Empieza una partida nueva: las puntuaciones vuelven a cero.", "将开始新游戏：分数重新计算。", "Начнётся новая игра: счёт обнулится."),
("START NEW GAME", "NEUES SPIEL STARTEN", "NOUVELLE PARTIE", "NUEVA PARTIDA", "开始新游戏", "НОВАЯ ИГРА"),
("Start a new game with this mode, map and AI players.", "Ein neues Spiel mit diesem Modus, dieser Karte und diesen KI-Spielern starten.", "Lancer une nouvelle partie avec ce mode, cette carte et ces joueurs IA.", "Empezar una partida nueva con este modo, mapa y jugadores IA.", "以此模式、地图和 AI 玩家开始新游戏。", "Начать новую игру с этим режимом, картой и ИИ."),
("The map the new game starts on.", "Die Karte, auf der das neue Spiel beginnt.", "La carte de la nouvelle partie.", "El mapa de la nueva partida.", "新游戏的地图。", "Карта новой игры."),
("The game fills up with AI players to this many.", "Das Spiel füllt bis zu so vielen Spielern mit KI auf.", "La partie se complète avec des IA jusqu'à ce nombre.", "La partida se completa con IA hasta este número.", "游戏用 AI 玩家补足到这个人数。", "Игра добавляет ИИ до этого числа игроков."),
("Back to the warp menu (Esc).", "Zurück zum Warp-Menü (Esc).", "Retour au menu warp (Échap).", "Volver al menú warp (Esc).", "返回跃迁菜单（Esc）。", "Назад в меню warp (Esc)."),
("PLAYERS", "SPIELER", "JOUEURS", "JUGADORES", "玩家", "ИГРОКИ"),
("ADD AI", "KI HINZUFÜGEN", "AJOUTER UNE IA", "AÑADIR IA", "添加 AI", "ДОБАВИТЬ ИИ"),
("REMOVE AI", "KI ENTFERNEN", "RETIRER UNE IA", "QUITAR IA", "移除 AI", "УБРАТЬ ИИ"),
("JOIN / SPECTATE", "MITSPIELEN / ZUSEHEN", "JOUER / OBSERVER", "JUGAR / OBSERVAR", "加入 / 观战", "ИГРАТЬ / СМОТРЕТЬ"),
("PLAYER SETUP", "SPIELER EINRICHTEN", "PROFIL DU JOUEUR", "CONFIGURAR JUGADOR", "玩家设置", "НАСТРОЙКА ИГРОКА"),
("One AI player more.", "Ein KI-Spieler mehr.", "Une IA de plus.", "Un jugador IA más.", "增加一个 AI 玩家。", "На одного ИИ больше."),
("One AI player less.", "Ein KI-Spieler weniger.", "Une IA de moins.", "Un jugador IA menos.", "减少一个 AI 玩家。", "На одного ИИ меньше."),
("Play, or watch the game as a spectator.", "Mitspielen oder als Zuschauer zusehen.", "Jouer, ou regarder en spectateur.", "Jugar u observar como espectador.", "参与游戏，或作为观众观战。", "Играть или смотреть как зритель."),
("Your name, character, saber and Force powers.", "Dein Name, Charakter, Lichtschwert und Machtkräfte.", "Ton nom, personnage, sabre et pouvoirs de la Force.", "Tu nombre, personaje, sable y poderes de la Fuerza.", "你的名字、角色、光剑和原力。", "Ваше имя, персонаж, меч и способности Силы."),
("Keep playing this game.", "Dieses Spiel weiterspielen.", "Continuer cette partie.", "Seguir jugando esta partida.", "继续玩这局游戏。", "Продолжить эту игру."),
("Change mode, map and settings.", "Modus, Karte und Einstellungen ändern.", "Changer le mode, la carte et les réglages.", "Cambiar modo, mapa y ajustes.", "更改模式、地图和设置。", "Сменить режим, карту и настройки."),
("Who plays: players, AI, free seats.", "Wer spielt: Spieler, KI, freie Plätze.", "Qui joue : joueurs, IA, places libres.", "Quién juega: jugadores, IA, plazas libres.", "谁在玩：玩家、AI、空位。", "Кто играет: игроки, ИИ, свободные места."),
("Hold to leave warp mode for the main menu.", "Halten, um den Warp-Modus zum Hauptmenü zu verlassen.", "Maintenir pour quitter le mode warp vers le menu principal.", "Mantén para salir del modo warp al menú principal.", "按住以退出跃迁模式，回到主菜单。", "Удерживайте, чтобы выйти из режима warp в главное меню."),
("Back to the game.", "Zurück ins Spiel.", "Retour au jeu.", "Volver al juego.", "返回游戏。", "Назад в игру."),
("Mode, map and bots.", "Modus, Karte und Bots.", "Mode, carte et bots.", "Modo, mapa y bots.", "模式、地图和机器人。", "Режим, карта и боты."),
("Resume", "Weiterspielen", "Reprendre", "Continuar", "继续", "Продолжить"),
("Change mode", "Modus ändern", "Changer de mode", "Cambiar modo", "更改模式", "Сменить режим"),
("Switch game", "Spiel wechseln", "Changer de jeu", "Cambiar de juego", "切换游戏", "Сменить игру"),
("Players", "Spieler", "Joueurs", "Jugadores", "玩家", "Игроки"),
("Quit to menu", "Zum Menü", "Quitter vers le menu", "Salir al menú", "退出到菜单", "Выйти в меню"),
("hold", "halten", "maintenir", "mantener", "按住", "удерживать"),
("Holocron", "Holocron", "Holocron", "Holocrón", "全息仪", "Голокрон"),
("Jedi Master", "Jedi-Meister", "Maître Jedi", "Maestro Jedi", "绝地大师", "Мастер-джедай"),
("Duel", "Duell", "Duel", "Duelo", "决斗", "Дуэль"),
("Single Player", "Einzelspieler", "Solo", "Un jugador", "单人", "Одиночная игра"),
("Team FFA", "Team-Deathmatch", "Équipes", "Por equipos", "团队混战", "Командный бой"),
("Siege", "Belagerung", "Siège", "Asedio", "围攻", "Осада"),
("Capture the Flag", "Capture the Flag", "Capture du drapeau", "Captura la bandera", "夺旗", "Захват флага"),
("Capture the Ysalamiri", "Capture the Ysalamiri", "Capture de l'Ysalamiri", "Captura el Ysalamiri", "夺取伊萨拉米", "Захват исаламири"),
("first to %i points", "wer zuerst %i Punkte hat", "premier à %i points", "el primero en llegar a %i puntos", "先得 %i 分者胜", "до %i очков"),
("%i kills wins", "%i Abschüsse gewinnen", "%i victimes pour gagner", "gana con %i bajas", "%i 次击杀获胜", "победа за %i убийств"),
("no kill limit", "kein Abschusslimit", "pas de limite de victimes", "sin límite de bajas", "无击杀上限", "без лимита убийств"),
("Online, room code %s", "Online, Raumcode %s", "En ligne, code du salon %s", "En línea, código de sala %s", "联机，房间代码 %s", "Онлайн, код комнаты %s"),
("Online", "Online", "En ligne", "En línea", "联机", "Онлайн"),
("On this computer", "Auf diesem Computer", "Sur cet ordinateur", "En este equipo", "本机", "На этом компьютере"),
("Players: %i, AI: %i, free: %i", "Spieler: %i, KI: %i, frei: %i", "Joueurs : %i, IA : %i, libres : %i", "Jugadores: %i, IA: %i, libres: %i", "玩家：%i，AI：%i，空位：%i", "Игроки: %i, ИИ: %i, свободно: %i"),
("%i free seats", "%i freie Plätze", "%i places libres", "%i plazas libres", "%i 个空位", "Свободных мест: %i"),
("Free seat", "Freier Platz", "Place libre", "Plaza libre", "空位", "Свободное место"),
("open for a player or AI", "frei für Spieler oder KI", "pour un joueur ou une IA", "para un jugador o IA", "可供玩家或 AI 加入", "для игрока или ИИ"),
("You - keyboard, controller", "Du - Tastatur, Controller", "Toi - clavier, manette", "Tú - teclado, mando", "你 - 键盘、手柄", "Вы - клавиатура, геймпад"),
("You - keyboard and mouse", "Du - Tastatur und Maus", "Toi - clavier et souris", "Tú - teclado y ratón", "你 - 键盘和鼠标", "Вы - клавиатура и мышь"),
("Player - online", "Spieler - online", "Joueur - en ligne", "Jugador - en línea", "玩家 - 联机", "Игрок - онлайн"),
("AI - level %i", "KI - Stufe %i", "IA - niveau %i", "IA - nivel %i", "AI - 等级 %i", "ИИ - уровень %i"),
("%s - spectating", "%s - schaut zu", "%s - observe", "%s - observando", "%s - 观战中", "%s - смотрит"),
("%s - won %i, lost %i", "%s - %i gewonnen, %i verloren", "%s - %i gagnées, %i perdues", "%s - %i ganadas, %i perdidas", "%s - 胜 %i，负 %i", "%s - побед %i, поражений %i"),
("%s - playing", "%s - spielt", "%s - joue", "%s - jugando", "%s - 游戏中", "%s - играет"),
# --- hints
("Select", "Auswählen", "Choisir", "Elegir", "选择", "Выбрать"),
("Back", "Zurück", "Retour", "Volver", "返回", "Назад"),
("Change", "Ändern", "Modifier", "Cambiar", "更改", "Изменить"),
("Move", "Bewegen", "Déplacer", "Mover", "移动", "Выбор"),
# --- HUD (cgame)
("first kill: a HUMAN", "erster Abschuss: ein MENSCH", "première victime : un HUMAIN", "primera baja: un HUMANO", "第一次击杀：真人", "первое убийство: ЧЕЛОВЕК"),
("final kill: a HUMAN", "letzter Abschuss: ein MENSCH", "dernière victime : un HUMAIN", "última baja: un HUMANO", "最后一次击杀：真人", "последнее убийство: ЧЕЛОВЕК"),
("next kill: anyone", "nächster Abschuss: egal wer", "prochaine victime : n'importe qui", "siguiente baja: cualquiera", "下一次击杀：任何人", "следующее убийство: любой"),
("rounds won: %i", "Runden gewonnen: %i", "manches gagnées : %i", "rondas ganadas: %i", "赢得回合：%i", "выиграно раундов: %i"),
# --- engine status lines
("registering the Warpzone name %s ...", "Warpzone-Name %s wird registriert ...", "enregistrement du nom Warpzone %s ...", "registrando el nombre de Warpzone %s ...", "正在注册 Warpzone 名称 %s ...", "регистрация имени Warpzone %s ..."),
("opening a room ...", "Raum wird geöffnet ...", "ouverture d'un salon ...", "abriendo una sala ...", "正在开启房间 ...", "открываем комнату ..."),
("Room code: %s", "Raumcode: %s", "Code du salon : %s", "Código de sala: %s", "房间代码：%s", "Код комнаты: %s"),
("room open. Code: %s", "Raum offen. Code: %s", "salon ouvert. Code : %s", "sala abierta. Código: %s", "房间已开启。代码：%s", "комната открыта. Код: %s"),
("room open in the Warpzone room list.", "Raum offen in der Warpzone-Raumliste.", "salon ouvert dans la liste Warpzone.", "sala abierta en la lista de Warpzone.", "房间已在 Warpzone 房间列表中开启。", "комната открыта в списке Warpzone."),
("room open for your friends.", "Raum offen für deine Freunde.", "salon ouvert pour tes amis.", "sala abierta para tus amigos.", "房间已向好友开放。", "комната открыта для друзей."),
("joined the room, connecting to the host ...", "Raum beigetreten, Verbindung zum Gastgeber ...", "salon rejoint, connexion à l'hôte ...", "en la sala, conectando con el anfitrión ...", "已加入房间，正在连接房主 ...", "вы в комнате, подключение к хозяину ..."),
("waiting for the host to let you in ...", "warte, bis der Gastgeber dich hereinlässt ...", "en attente de l'accord de l'hôte ...", "esperando a que el anfitrión te deje entrar ...", "等待房主允许你进入 ...", "ждём, пока хозяин впустит вас ..."),
("the host did not let you in.", "der Gastgeber hat dich nicht hereingelassen.", "l'hôte ne t'a pas laissé entrer.", "el anfitrión no te dejó entrar.", "房主没有让你进入。", "хозяин вас не впустил."),
("%s joined the room.", "%s ist dem Raum beigetreten.", "%s a rejoint le salon.", "%s se ha unido a la sala.", "%s 加入了房间。", "%s вошёл в комнату."),
("connected to the host (relayed).", "mit dem Gastgeber verbunden (über Relay).", "connecté à l'hôte (relais).", "conectado con el anfitrión (relé).", "已连接房主（中继）。", "подключено к хозяину (через ретранслятор)."),
("connected to the host (direct).", "mit dem Gastgeber verbunden (direkt).", "connecté à l'hôte (direct).", "conectado con el anfitrión (directo).", "已连接房主（直连）。", "подключено к хозяину (напрямую)."),
("the host left.", "der Gastgeber ist gegangen.", "l'hôte est parti.", "el anfitrión se ha ido.", "房主已离开。", "хозяин ушёл."),
("no open room of this version right now: host one!", "gerade kein offener Raum dieser Version: eröffne einen!", "aucun salon ouvert de cette version : héberges-en un !", "ahora no hay salas abiertas de esta versión: ¡crea una!", "现在没有此版本的开放房间：创建一个吧！", "сейчас нет открытых комнат этой версии: создайте свою!"),
("could not start: %s", "Start fehlgeschlagen: %s", "démarrage impossible : %s", "no se pudo iniciar: %s", "无法启动：%s", "не удалось запустить: %s"),
("already in a room: leave it first.", "schon in einem Raum: verlasse ihn zuerst.", "déjà dans un salon : quitte-le d'abord.", "ya estás en una sala: sal primero.", "已在房间中：请先离开。", "вы уже в комнате: сначала выйдите."),
("connecting to Warpzone ...", "Verbindung zu Warpzone ...", "connexion à Warpzone ...", "conectando con Warpzone ...", "正在连接 Warpzone ...", "подключение к Warpzone ..."),
("joining %s ...", "trete %s bei ...", "connexion à %s ...", "uniéndose a %s ...", "正在加入 %s ...", "вход в %s ..."),
("left the room.", "Raum verlassen.", "salon quitté.", "has salido de la sala.", "已离开房间。", "вы вышли из комнаты."),
("type the room code first.", "gib zuerst den Raumcode ein.", "tape d'abord le code du salon.", "escribe primero el código de la sala.", "请先输入房间代码。", "сначала введите код комнаты."),
("looking for an open room ...", "suche einen offenen Raum ...", "recherche d'un salon ouvert ...", "buscando una sala abierta ...", "正在寻找开放房间 ...", "ищем открытую комнату ..."),
("Host a game or join one: friends join from the Warpzone launcher too.", "Eröffne ein Spiel oder tritt einem bei: Freunde können auch aus dem Warpzone-Launcher beitreten.", "Héberge une partie ou rejoins-en une : tes amis peuvent aussi rejoindre depuis le lanceur Warpzone.", "Crea una partida o únete a una: los amigos también pueden unirse desde el lanzador de Warpzone.", "创建或加入游戏：好友也可以从 Warpzone 启动器加入。", "Создайте игру или присоединитесь: друзья могут войти и из лаунчера Warpzone."),
("Host a game here, or join one by its code. Friends can also join from the Warpzone launcher.", "Eröffne hier ein Spiel oder tritt per Code bei. Freunde können auch aus dem Warpzone-Launcher beitreten.", "Héberge une partie ici, ou rejoins-en une par son code. Tes amis peuvent aussi rejoindre depuis le lanceur Warpzone.", "Crea aquí una partida o únete con su código. Los amigos también pueden unirse desde el lanzador de Warpzone.", "在这里创建游戏，或用代码加入。好友也可以从 Warpzone 启动器加入。", "Создайте игру здесь или войдите по коду. Друзья могут войти и из лаунчера Warpzone."),
("No other Warpzone games found on this computer.", "Keine anderen Warpzone-Spiele auf diesem Computer gefunden.", "Aucun autre jeu Warpzone sur cet ordinateur.", "No hay otros juegos de Warpzone en este equipo.", "本机上没有找到其他 Warpzone 游戏。", "Других игр Warpzone на этом компьютере нет."),
("Pick a game (page %i of %i): it loads while you play on.", "Wähle ein Spiel (Seite %i von %i): es lädt, während du weiterspielst.", "Choisis un jeu (page %i sur %i) : il se charge pendant que tu joues.", "Elige un juego (página %i de %i): carga mientras sigues jugando.", "选择一个游戏（第 %i 页，共 %i 页）：它会在你继续游戏时加载。", "Выберите игру (страница %i из %i): она загрузится, пока вы играете."),
("Pick a game: it loads in the background while you play on.", "Wähle ein Spiel: es lädt im Hintergrund, während du weiterspielst.", "Choisis un jeu : il se charge en arrière-plan pendant que tu joues.", "Elige un juego: carga en segundo plano mientras sigues jugando.", "选择一个游戏：它会在后台加载，你可以继续玩。", "Выберите игру: она загрузится в фоне, пока вы играете."),
("Looking for games...", "Suche Spiele ...", "Recherche des jeux...", "Buscando juegos...", "正在查找游戏...", "Ищем игры..."),
("leave the room before you change the player.", "verlasse den Raum, bevor du den Spieler wechselst.", "quitte le salon avant de changer de joueur.", "sal de la sala antes de cambiar de jugador.", "更换玩家前请先离开房间。", "выйдите из комнаты, прежде чем сменить игрока."),
("Playing as %s.", "Du spielst als %s.", "Tu joues en tant que %s.", "Juegas como %s.", "当前玩家：%s。", "Вы играете как %s."),
("Only one player on this machine: add more in the Warpzone launcher.", "Nur ein Spieler auf diesem Rechner: weitere im Warpzone-Launcher hinzufügen.", "Un seul joueur sur cet ordinateur : ajoutes-en dans le lanceur Warpzone.", "Solo hay un jugador en este equipo: añade más en el lanzador de Warpzone.", "本机只有一个玩家：可在 Warpzone 启动器中添加。", "На этом компьютере один игрок: добавьте других в лаунчере Warpzone."),
("joining the room ...", "trete dem Raum bei ...", "connexion au salon ...", "uniéndose a la sala ...", "正在加入房间 ...", "вход в комнату ..."),
("main account", "Hauptkonto", "compte principal", "cuenta principal", "主账户", "основная учётная запись"),
("the switch was called off: %s", "der Wechsel wurde abgebrochen: %s", "le changement a été annulé : %s", "el cambio se ha cancelado: %s", "切换已取消：%s", "переход отменён: %s"),
("cannot coordinate the switch: %s", "Wechsel kann nicht abgestimmt werden: %s", "impossible de coordonner le changement : %s", "no se puede coordinar el cambio: %s", "无法协调切换：%s", "не удаётся согласовать переход: %s"),
("cannot start %s: %s", "%s kann nicht starten: %s", "impossible de lancer %s : %s", "no se puede iniciar %s: %s", "无法启动 %s：%s", "не удаётся запустить %s: %s"),
("a switch is already under way.", "ein Wechsel läuft schon.", "un changement est déjà en cours.", "ya hay un cambio en curso.", "已有切换正在进行。", "переход уже идёт."),
("that is this game.", "das ist dieses Spiel.", "c'est ce jeu-ci.", "es este mismo juego.", "这就是当前游戏。", "это и есть эта игра."),
("only the host can switch the game for everybody.", "nur der Gastgeber kann das Spiel für alle wechseln.", "seul l'hôte peut changer de jeu pour tous.", "solo el anfitrión puede cambiar el juego para todos.", "只有房主可以为所有人切换游戏。", "сменить игру для всех может только хозяин."),
("%s cannot take over seamlessly on this machine; leave the room to switch alone.", "%s kann auf diesem Rechner nicht nahtlos übernehmen; verlasse den Raum, um allein zu wechseln.", "%s ne peut pas prendre le relais sans coupure ici ; quitte le salon pour changer seul.", "%s no puede tomar el relevo sin pausa en este equipo; sal de la sala para cambiar solo.", "%s 无法在本机无缝接管；离开房间后可单独切换。", "%s не может бесшовно продолжить на этом компьютере; выйдите из комнаты, чтобы перейти одному."),
("the host switches to %s; this machine follows when everybody is ready.", "der Gastgeber wechselt zu %s; dieser Rechner folgt, sobald alle bereit sind.", "l'hôte passe à %s ; cet ordinateur suit quand tout le monde est prêt.", "el anfitrión cambia a %s; este equipo le sigue cuando todos estén listos.", "房主正在切换到 %s；所有人准备好后本机跟随。", "хозяин переходит в %s; этот компьютер последует, когда все будут готовы."),
# --- friends
("FRIENDS", "FREUNDE", "AMIS", "AMIGOS", "好友", "ДРУЗЬЯ"),
("Your Warpzone friends: join their games, add new friends.", "Deine Warpzone-Freunde: ihren Spielen beitreten, neue Freunde hinzufügen.", "Tes amis Warpzone : rejoins leurs parties, ajoute de nouveaux amis.", "Tus amigos de Warpzone: únete a sus partidas, añade amigos nuevos.", "你的 Warpzone 好友：加入他们的游戏，添加新好友。", "Друзья в Warpzone: присоединяйтесь к их играм, добавляйте новых."),
("Your friend code:", "Dein Freundescode:", "Ton code ami :", "Tu código de amigo:", "你的好友代码：", "Ваш код друга:"),
("Add a friend by code:", "Freund per Code hinzufügen:", "Ajouter un ami par code :", "Añadir amigo con código:", "用代码添加好友：", "Добавить друга по коду:"),
("Type a friend's code and send a request.", "Gib den Code eines Freundes ein und sende eine Anfrage.", "Tape le code d'un ami et envoie une demande.", "Escribe el código de un amigo y envía una solicitud.", "输入好友代码并发送请求。", "Введите код друга и отправьте запрос."),
("ADD", "HINZUFÜGEN", "AJOUTER", "AÑADIR", "添加", "ДОБАВИТЬ"),
("JOIN", "BEITRETEN", "REJOINDRE", "UNIRSE", "加入", "ВОЙТИ"),
("REFRESH", "AKTUALISIEREN", "ACTUALISER", "ACTUALIZAR", "刷新", "ОБНОВИТЬ"),
("ACCEPT", "ANNEHMEN", "ACCEPTER", "ACEPTAR", "接受", "ПРИНЯТЬ"),
("DECLINE", "ABLEHNEN", "REFUSER", "RECHAZAR", "拒绝", "ОТКЛОНИТЬ"),
("Join this friend's Jedi Outcast room.", "Dem Jedi-Outcast-Raum dieses Freundes beitreten.", "Rejoindre le salon Jedi Outcast de cet ami.", "Unirse a la sala de Jedi Outcast de este amigo.", "加入该好友的 Jedi Outcast 房间。", "Войти в комнату Jedi Outcast этого друга."),
("Load the friend list again.", "Freundesliste neu laden.", "Recharger la liste d'amis.", "Volver a cargar la lista de amigos.", "重新加载好友列表。", "Загрузить список друзей заново."),
("Loading friends...", "Lade Freunde ...", "Chargement des amis...", "Cargando amigos...", "正在加载好友...", "Загрузка друзей..."),
("No friends yet: share your code or add a friend by theirs.", "Noch keine Freunde: teile deinen Code oder füge jemanden per Code hinzu.", "Pas encore d'amis : partage ton code ou ajoute un ami avec le sien.", "Aún no tienes amigos: comparte tu código o añade a alguien con el suyo.", "还没有好友：分享你的代码，或用对方的代码添加。", "Друзей пока нет: поделитесь кодом или добавьте друга по его коду."),
("Could not load the friends: %s", "Freunde konnten nicht geladen werden: %s", "Impossible de charger les amis : %s", "No se pudieron cargar los amigos: %s", "无法加载好友：%s", "Не удалось загрузить друзей: %s"),
("Friends need a Warpzone name: host or join a game once.", "Freunde brauchen einen Warpzone-Namen: eröffne oder betritt einmal ein Spiel.", "Les amis demandent un nom Warpzone : héberge ou rejoins une partie une fois.", "Los amigos necesitan un nombre de Warpzone: crea o únete a una partida una vez.", "好友功能需要 Warpzone 名称：先创建或加入一次游戏。", "Для друзей нужно имя Warpzone: один раз создайте игру или войдите в неё."),
("%i friends, %i online", "%i Freunde, %i online", "%i amis, %i en ligne", "%i amigos, %i en línea", "%i 位好友，%i 位在线", "Друзей: %i, онлайн: %i"),
("%s - in a Jedi Outcast room", "%s - in einem Jedi-Outcast-Raum", "%s - dans un salon Jedi Outcast", "%s - en una sala de Jedi Outcast", "%s - 在 Jedi Outcast 房间中", "%s - в комнате Jedi Outcast"),
("%s - playing Jedi Outcast", "%s - spielt Jedi Outcast", "%s - joue à Jedi Outcast", "%s - jugando a Jedi Outcast", "%s - 正在玩 Jedi Outcast", "%s - играет в Jedi Outcast"),
("%s - playing %s", "%s - spielt %s", "%s - joue à %s", "%s - jugando a %s", "%s - 正在玩 %s", "%s - играет в %s"),
("%s - online", "%s - online", "%s - en ligne", "%s - en línea", "%s - 在线", "%s - онлайн"),
("%s - offline", "%s - offline", "%s - hors ligne", "%s - desconectado", "%s - 离线", "%s - не в сети"),
("Friend request from %s", "Freundschaftsanfrage von %s", "Demande d'ami de %s", "Solicitud de amistad de %s", "来自 %s 的好友请求", "Запрос в друзья от %s"),
("%s wants to be your friend: answer in FRIENDS.", "%s möchte dein Freund sein: antworte unter FREUNDE.", "%s veut être ton ami : réponds dans AMIS.", "%s quiere ser tu amigo: responde en AMIGOS.", "%s 想加你为好友：请在“好友”中回复。", "%s хочет дружить: ответьте в разделе ДРУЗЬЯ."),
("%s accepted your friend request.", "%s hat deine Freundschaftsanfrage angenommen.", "%s a accepté ta demande d'ami.", "%s ha aceptado tu solicitud de amistad.", "%s 接受了你的好友请求。", "%s принял(а) ваш запрос в друзья."),
("Request sent.", "Anfrage gesendet.", "Demande envoyée.", "Solicitud enviada.", "请求已发送。", "Запрос отправлен."),
("You are friends now.", "Ihr seid jetzt Freunde.", "Vous êtes amis maintenant.", "Ahora sois amigos.", "你们现在是好友了。", "Теперь вы друзья."),
("Type the friend's code first.", "Gib zuerst den Code des Freundes ein.", "Tape d'abord le code de l'ami.", "Escribe primero el código del amigo.", "请先输入好友代码。", "Сначала введите код друга."),
("Could not send the request: %s", "Anfrage konnte nicht gesendet werden: %s", "Impossible d'envoyer la demande : %s", "No se pudo enviar la solicitud: %s", "无法发送请求：%s", "Не удалось отправить запрос: %s"),
("Could not answer: %s", "Antwort fehlgeschlagen: %s", "Réponse impossible : %s", "No se pudo responder: %s", "无法回复：%s", "Не удалось ответить: %s"),
("%s has no Jedi Outcast room you can join right now.", "%s hat gerade keinen Jedi-Outcast-Raum, dem du beitreten kannst.", "%s n'a pas de salon Jedi Outcast ouvert pour toi en ce moment.", "%s no tiene ahora una sala de Jedi Outcast a la que puedas unirte.", "%s 目前没有你可以加入的 Jedi Outcast 房间。", "У %s сейчас нет комнаты Jedi Outcast, куда можно войти."),
("Looking for %s's room ...", "Suche den Raum von %s ...", "Recherche du salon de %s ...", "Buscando la sala de %s ...", "正在查找 %s 的房间 ...", "Ищем комнату %s ..."),
# --- replays
("REPLAYS", "REPLAYS", "REPLAYS", "REPETICIONES", "回放", "ПОВТОРЫ"),
("Watch your recorded matches.", "Deine aufgezeichneten Partien ansehen.", "Regarder tes parties enregistrées.", "Ver tus partidas grabadas.", "观看你录制的比赛。", "Смотреть записанные матчи."),
("Every match you play is recorded here. The newest 40 are kept.", "Jede Partie wird hier aufgezeichnet. Die neuesten 40 bleiben.", "Chaque partie est enregistrée ici. Les 40 plus récentes sont gardées.", "Cada partida se graba aquí. Se guardan las 40 más recientes.", "你玩的每场比赛都会录制在这里，保留最新的 40 场。", "Каждый матч записывается здесь. Хранятся 40 последних."),
("Pick a match and watch it. START or B ends the replay.", "Partie wählen und ansehen. START oder B beendet die Wiedergabe.", "Choisis une partie et regarde-la. START ou B arrête la lecture.", "Elige una partida y mírala. START o B termina la repetición.", "选择一场比赛观看。START 或 B 结束回放。", "Выберите матч и смотрите. START или B завершает повтор."),
("Back to the Warpzone menu.", "Zurück zum Warpzone-Menü.", "Retour au menu Warpzone.", "Volver al menú de Warpzone.", "返回 Warpzone 菜单。", "Назад в меню Warpzone."),
("WATCH", "ANSEHEN", "REGARDER", "VER", "观看", "СМОТРЕТЬ"),
("Watch the selected match.", "Die gewählte Partie ansehen.", "Regarder la partie choisie.", "Ver la partida elegida.", "观看选中的比赛。", "Смотреть выбранный матч."),
# --- ranked ladder
("RANKED DUEL", "RANGLISTEN-DUELL", "DUEL CLASSÉ", "DUELO CLASIFICATORIO", "排位决斗", "РЕЙТИНГОВАЯ ДУЭЛЬ"),
("RANKED BOOKENDS", "RANGLISTEN-BOOKENDS", "BOOKENDS CLASSÉ", "BOOKENDS CLASIFICATORIO", "排位 BOOKENDS", "РЕЙТИНГОВЫЙ BOOKENDS"),
("One against one for your Warpzone ladder rating. Press again to leave the queue.", "Einer gegen einen um deine Warpzone-Wertung. Nochmal drücken verlässt die Warteschlange.", "Un contre un pour ton classement Warpzone. Appuie à nouveau pour quitter la file.", "Uno contra uno por tu puntuación de Warpzone. Pulsa otra vez para salir de la cola.", "一对一争夺 Warpzone 排位分。再按一次退出排队。", "Один на один за рейтинг Warpzone. Нажмите ещё раз, чтобы выйти из очереди."),
("A Bookends game against another player (bots in between): the rounds won count for the ladder.", "Eine Bookends-Partie gegen einen anderen Spieler (Bots dazwischen): die gewonnenen Runden zählen für die Rangliste.", "Une partie Bookends contre un autre joueur (des bots entre vous) : les manches gagnées comptent pour le classement.", "Una partida de Bookends contra otro jugador (con bots): las rondas ganadas cuentan para la clasificación.", "与另一名玩家进行 Bookends 对局（中间有机器人）：赢得的回合计入排位。", "Игра Bookends против другого игрока (с ботами): выигранные раунды идут в рейтинг."),
("ranked duel", "Ranglisten-Duell", "duel classé", "duelo clasificatorio", "排位决斗", "рейтинговая дуэль"),
("ranked Bookends", "Ranglisten-Bookends", "Bookends classé", "Bookends clasificatorio", "排位 Bookends", "рейтинговый Bookends"),
("Duel: %s", "Duell: %s", "Duel : %s", "Duelo: %s", "决斗：%s", "Дуэль: %s"),
("Bookends: %s", "Bookends: %s", "Bookends : %s", "Bookends: %s", "Bookends：%s", "Bookends: %s"),
("placing", "Einstufung", "placement", "clasificándose", "定级中", "калибровка"),
("left the queue.", "Warteschlange verlassen.", "file quittée.", "has salido de la cola.", "已退出排队。", "вы вышли из очереди."),
("leave the room before you queue for a ranked game.", "verlasse den Raum, bevor du dich für ein Ranglistenspiel anstellst.", "quitte le salon avant de rejoindre une file classée.", "sal de la sala antes de entrar en una cola clasificatoria.", "排位前请先离开房间。", "выйдите из комнаты, прежде чем вставать в рейтинговую очередь."),
("looking for an opponent (%s) ...", "suche einen Gegner (%s) ...", "recherche d'un adversaire (%s) ...", "buscando rival (%s) ...", "正在寻找对手（%s）...", "поиск соперника (%s) ..."),
("looking for an opponent (%s) ... %i waiting", "suche einen Gegner (%s) ... %i warten", "recherche d'un adversaire (%s) ... %i en attente", "buscando rival (%s) ... %i esperando", "正在寻找对手（%s）... %i 人等待中", "поиск соперника (%s) ... ждут: %i"),
("opponent found: starting the %s ...", "Gegner gefunden: %s startet ...", "adversaire trouvé : lancement du %s ...", "rival encontrado: empieza el %s ...", "已找到对手：%s 即将开始 ...", "соперник найден: начинается %s ..."),
("you host the %s: waiting for your opponent ...", "du leitest das %s: warte auf den Gegner ...", "tu héberges le %s : en attente de l'adversaire ...", "eres el anfitrión del %s: esperando al rival ...", "你是 %s 的主机：等待对手 ...", "вы хост (%s): ждём соперника ..."),
("%s: you won!", "%s: gewonnen!", "%s : tu as gagné !", "%s: ¡has ganado!", "%s：你赢了！", "%s: вы победили!"),
("%s: a draw.", "%s: unentschieden.", "%s : match nul.", "%s: empate.", "%s：平局。", "%s: ничья."),
("%s: you lost.", "%s: verloren.", "%s : tu as perdu.", "%s: has perdido.", "%s：你输了。", "%s: вы проиграли."),
("your opponent left the match.", "dein Gegner hat das Spiel verlassen.", "ton adversaire a quitté la partie.", "tu rival ha abandonado la partida.", "你的对手离开了比赛。", "соперник покинул матч."),
("The last ranked match was rated.", "Das letzte Ranglistenspiel wurde gewertet.", "Le dernier match classé a été comptabilisé.", "La última partida clasificatoria se ha puntuado.", "上一场排位赛已计分。", "Последний рейтинговый матч засчитан."),
("The last ranked match was not rated (%s).", "Das letzte Ranglistenspiel wurde nicht gewertet (%s).", "Le dernier match classé n'a pas été comptabilisé (%s).", "La última partida clasificatoria no se ha puntuado (%s).", "上一场排位赛未计分（%s）。", "Последний рейтинговый матч не засчитан (%s)."),
# --- achievements (names and descriptions also go into the descriptor: ACH below)
("Achievement unlocked", "Erfolg freigeschaltet", "Succès débloqué", "Logro desbloqueado", "成就已解锁", "Достижение получено"),
# --- spectators, mods (0.1.12)
("Watch a game as a spectator: the room of the code above, or any room that lets you watch.", "Einem Spiel zuschauen: dem Raum mit dem Code oben oder irgendeinem Raum, der Zuschauer erlaubt.", "Regarder une partie en spectateur : le salon du code ci-dessus, ou un salon qui accepte les spectateurs.", "Ver una partida como espectador: la sala del código de arriba o cualquier sala que lo permita.", "以观众身份观战：上方代码的房间，或任何允许观战的房间。", "Смотреть игру зрителем: комната с кодом выше или любая комната, где можно смотреть."),
("Host on a map from a mod (Mods page of the Warpzone launcher). Click for the next one.", "Auf einer Karte aus einer Mod spielen (Mods-Seite im Warpzone-Launcher). Klick für die nächste.", "Héberger sur une carte d'un mod (page Mods du lanceur Warpzone). Clique pour la suivante.", "Crear en un mapa de un mod (página Mods del lanzador de Warpzone). Pulsa para el siguiente.", "使用模组中的地图开局（Warpzone 启动器的模组页面）。点击切换下一张。", "Играть на карте из мода (страница модов в лаунчере Warpzone). Нажмите для следующей."),
("Mod map: %s", "Mod-Karte: %s", "Carte de mod : %s", "Mapa de mod: %s", "模组地图：%s", "Карта мода: %s"),
("Mod map: none", "Mod-Karte: keine", "Carte de mod : aucune", "Mapa de mod: ninguno", "模组地图：无", "Карта мода: нет"),
("Mod maps: none installed", "Mod-Karten: keine installiert", "Cartes de mods : aucune", "Mapas de mods: ninguno", "模组地图：未安装", "Карт из модов нет"),
("watching the room, connecting to the host ...", "Zuschauer im Raum, Verbindung zum Gastgeber ...", "spectateur du salon, connexion à l'hôte ...", "espectador en la sala, conectando con el anfitrión ...", "正在观战，正在连接房主 ...", "вы зритель, подключение к хозяину ..."),
("getting the mods of this room ...", "lade die Mods dieses Raums ...", "téléchargement des mods de ce salon ...", "descargando los mods de esta sala ...", "正在获取此房间的模组 ...", "загрузка модов этой комнаты ..."),
("%s is watching.", "%s schaut zu.", "%s regarde.", "%s está mirando.", "%s 正在观战。", "%s смотрит."),
("mods ready.", "Mods bereit.", "mods prêts.", "mods listos.", "模组已就绪。", "моды готовы."),
("could not get the room's mods: %s", "die Mods des Raums kamen nicht: %s", "impossible d'obtenir les mods du salon : %s", "no se pudieron obtener los mods de la sala: %s", "无法获取房间的模组：%s", "не удалось получить моды комнаты: %s"),
("no room to watch right now.", "gerade kein Raum zum Zuschauen.", "aucun salon à regarder pour l'instant.", "ahora no hay salas para ver.", "目前没有可观战的房间。", "сейчас нет комнат для просмотра."),
("joining %s to watch ...", "trete %s als Zuschauer bei ...", "connexion à %s en spectateur ...", "entrando en %s como espectador ...", "正在以观众身份加入 %s ...", "вход в %s зрителем ..."),
("looking for a room to watch ...", "suche einen Raum zum Zuschauen ...", "recherche d'un salon à regarder ...", "buscando una sala para ver ...", "正在寻找可观战的房间 ...", "поиск комнаты для просмотра ..."),
("mod archive: %s", "Mod-Archiv: %s", "archive de mods : %s", "archivo de mods: %s", "模组库：%s", "архив модов: %s"),
("mod installed: %i mod(s) active.", "Mod installiert: %i Mod(s) aktiv.", "mod installé : %i mod(s) actif(s).", "mod instalado: %i mod(s) activo(s).", "模组已安装：%i 个模组已启用。", "мод установлен: активно модов: %i."),
("mod removed: %i mod(s) active.", "Mod entfernt: %i Mod(s) aktiv.", "mod retiré : %i mod(s) actif(s).", "mod quitado: %i mod(s) activo(s).", "模组已移除：%i 个模组已启用。", "мод удалён: активно модов: %i."),
("installing %s ...", "installiere %s ...", "installation de %s ...", "instalando %s ...", "正在安装 %s ...", "установка %s ..."),
("no maps from mods yet: add some on the Mods page of the Warpzone launcher.", "noch keine Karten aus Mods: füge welche auf der Mods-Seite im Warpzone-Launcher hinzu.", "pas encore de cartes de mods : ajoute-en sur la page Mods du lanceur Warpzone.", "aún no hay mapas de mods: añade alguno en la página Mods del lanzador de Warpzone.", "还没有模组地图：请在 Warpzone 启动器的模组页面添加。", "карт из модов пока нет: добавьте их на странице модов в лаунчере Warpzone."),
]

# The descriptor's [[achievements]]: id, scope, points, then (en, de, fr, es, zh-Hans, ru) name and description.
# The engine's list (net_warpzone.cpp wzAchDefs) and the game's (g_wzach.c) use the same ids.
ACH = [
("first-kill", "player", 5, ("First Blood", "Erster Treffer", "Premier sang", "Primera sangre", "第一滴血", "Первая кровь"),
 ("Defeat an opponent.", "Besiege einen Gegner.", "Bats un adversaire.", "Derrota a un rival.", "击败一名对手。", "Победите соперника.")),
("saber-throw", "player", 15, ("Boomerang", "Bumerang", "Boomerang", "Bumerán", "回旋镖", "Бумеранг"),
 ("Defeat an opponent with a thrown lightsaber.", "Besiege einen Gegner mit einem geworfenen Lichtschwert.", "Bats un adversaire avec un sabre laser lancé.", "Derrota a un rival con un sable de luz lanzado.", "用投掷出的光剑击败一名对手。", "Победите соперника брошенным световым мечом.")),
("lightning", "player", 15, ("Unlimited Power", "Unbegrenzte Macht", "Puissance illimitée", "Poder ilimitado", "无限力量", "Безграничная мощь"),
 ("Defeat an opponent with Force Lightning.", "Besiege einen Gegner mit Machtblitzen.", "Bats un adversaire avec l'éclair de Force.", "Derrota a un rival con el rayo de la Fuerza.", "用原力闪电击败一名对手。", "Победите соперника молнией Силы.")),
("spree", "player", 20, ("Unstoppable", "Unaufhaltsam", "Inarrêtable", "Imparable", "势不可挡", "Неудержимый"),
 ("Defeat five opponents in a row without dying.", "Besiege fünf Gegner hintereinander, ohne zu sterben.", "Bats cinq adversaires d'affilée sans mourir.", "Derrota a cinco rivales seguidos sin morir.", "不死连续击败五名对手。", "Победите пятерых соперников подряд, не погибнув.")),
("match-win", "player", 20, ("Champion", "Champion", "Champion", "Campeón", "冠军", "Чемпион"),
 ("Finish a match in first place.", "Beende eine Partie auf dem ersten Platz.", "Termine une partie à la première place.", "Termina una partida en primer lugar.", "以第一名结束一场比赛。", "Завершите матч на первом месте.")),
("bookends-round", "player", 10, ("Bookends", "Bookends", "Bookends", "Bookends", "Bookends", "Bookends"),
 ("Win a Bookends round.", "Gewinne eine Bookends-Runde.", "Gagne une manche Bookends.", "Gana una ronda de Bookends.", "赢得一轮 Bookends。", "Выиграйте раунд Bookends.")),
("hat-trick", "player", 25, ("Hat Trick", "Hattrick", "Coup du chapeau", "Triplete", "帽子戏法", "Хет-трик"),
 ("Win three Bookends rounds.", "Gewinne drei Bookends-Runden.", "Gagne trois manches Bookends.", "Gana tres rondas de Bookends.", "赢得三轮 Bookends。", "Выиграйте три раунда Bookends.")),
("duelist", "player", 15, ("Duelist", "Duellant", "Duelliste", "Duelista", "决斗者", "Дуэлянт"),
 ("Win a duel.", "Gewinne ein Duell.", "Gagne un duel.", "Gana un duelo.", "赢得一场决斗。", "Победите в дуэли.")),
("flag-capture", "player", 15, ("Flag Runner", "Fahnenträger", "Porte-drapeau", "Portador de bandera", "夺旗手", "Знаменосец"),
 ("Capture the enemy flag.", "Erobere die gegnerische Flagge.", "Capture le drapeau ennemi.", "Captura la bandera enemiga.", "夺取敌方旗帜。", "Захватите вражеский флаг.")),
("together", "game", 10, ("Not Alone", "Nicht allein", "Pas seul", "No estás solo", "并肩作战", "Не в одиночку"),
 ("Finish a match with another human player.", "Beende eine Partie mit einem anderen menschlichen Spieler.", "Termine une partie avec un autre joueur humain.", "Termina una partida con otro jugador humano.", "与另一名真人玩家完成一场比赛。", "Завершите матч вместе с другим живым игроком.")),
("push-off", "player", 15, ("Mind the Gap", "Vorsicht, Abgrund", "Attention à la marche", "Cuidado con el hueco", "小心脚下", "Осторожно, обрыв"),
 ("Send an opponent to their doom with the Force.", "Schick einen Gegner mit der Macht in den Abgrund.", "Envoie un adversaire dans le vide avec la Force.", "Manda a un rival al vacío con la Fuerza.", "用原力把对手推下深渊。", "Отправьте соперника в пропасть с помощью Силы.")),
]
T += [a[3] for a in ACH if a[3][0] not in set(r[0] for r in T)]	# "Bookends" is there already

def toml_str(t):
    return '"' + t.replace('\\', '\\\\').replace('"', '\\"') + '"'

def write_descriptor(root):
    # the [[achievements]] block of packaging/warpzone/jedi-outcast.toml, between its markers
    path = os.path.join(root, "packaging", "warpzone", "jedi-outcast.toml")
    begin, end = "# --- achievements (tools/i18n.py writes this block)\n", "# --- end of achievements\n"
    lines = [begin]
    for ident, scope, points, name, desc in ACH:
        lines.append("\n[[achievements]]\n")
        lines.append('id = "%s"\npoints = %d\nscope = "%s"\nicon = "achievements/%s.png"\n' % (ident, points, scope, ident))
        lines.append("name = { %s }\n" % ", ".join("%s = %s" % (('"zh-Hans"' if l == "zh-Hans" else l), toml_str(n)) for l, n in zip(LANGS, name)))
        lines.append("description = { %s }\n" % ", ".join("%s = %s" % (('"zh-Hans"' if l == "zh-Hans" else l), toml_str(d)) for l, d in zip(LANGS, desc)))
    lines.append(end)
    s = open(path, encoding="utf-8").read()
    if begin in s:
        s = s[:s.index(begin)] + "".join(lines) + s[s.index(end) + len(end):]
    else:
        s = s.rstrip("\n") + "\n\n" + "".join(lines)
    open(path, "w", encoding="utf-8").write(s)

def key_of(en):
    k = re.sub(r"%[a-z]", "x", en.lower())
    k = re.sub(r"[^a-z0-9]+", "-", k).strip("-")
    return "jk2-" + (k[:48].rstrip("-") or "x")

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    out = os.path.join(root, "assets", "wz", "i18n")
    os.makedirs(out, exist_ok=True)
    keys, seen = [], set()
    for row in T:
        assert len(row) == 6, row
        k = key_of(row[0])
        n = 2
        while k in seen:
            k = key_of(row[0]) + "-%d" % n; n += 1
        seen.add(k); keys.append(k)
        ph = re.findall(r"%[a-z]", row[0])
        for i, txt in enumerate(row):
            assert re.findall(r"%[a-z]", txt) == ph, (LANGS[i], row)
            assert "{" not in txt and "}" not in txt and "\n" not in txt, txt
    if len(set(r[0] for r in T)) != len(T):
        sys.exit("duplicate English text")
    for i, lang in enumerate(LANGS):
        with open(os.path.join(out, lang + ".ftl"), "w", encoding="utf-8") as f:
            f.write("# JK2 Warpzone's own UI text (%s). Generated by tools/i18n.py: edit it there.\n" % lang)
            for k, row in zip(keys, T):
                f.write("%s = %s\n" % (k, row[i]))
    write_descriptor(root)
    print("%d strings, %d languages -> %s; %d achievements in the descriptor" % (len(T), len(LANGS), out, len(ACH)))

if __name__ == "__main__":
    main()
