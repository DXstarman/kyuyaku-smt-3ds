// The lower screen while walking: the objective, side objectives and recent memories (the conversations the game kept, memory.inc).
// The words of the objectives are this project's own; nothing here quotes the games. A step is done once its story flag is set
// (either of two). The current one follows the last one done, so it is right for saves made before this existed.
enum { WIDE = 36, MOST_TALKS = 850, MOST_LINES = 170 };
typedef struct { int flag, other; const char *text[2], *hint[3]; int only; } Goal;   // other: one or two more flags (8 bits each). only: a step of one road (needs that flag), or below zero of the two others
typedef struct { const char *text, *hint[3]; } Side;
static const Goal goals1[] = {
    { 0x07, 0, { "Talk to your mother at home." }, { "She has something to ask of you." } },
    { 0x17, 0, { "Order your coffee at the cafe in", "the mall." }, { "The money she gave you is enough.", "The master there knows you." } },
    { 0x09, 0, { "Look around the mall." }, { "There was a murder last night, and", "someone is behind the drugstore." } },
    { 0x05, 0, { "Go home and get some rest." }, { "Look around town first if you like,", "then use the bed in your room." } },
    { 0x06, 0, { "Visit Inokashira Park." }, { "Someone has been asking for you.", "He waits in the park." } },
    { 0x0F, 0, { "Leave town by the station." }, { "The trains did not run before.", "Try the entrance again." } },
    { 0x14, 0, { "Get out of the hospital." }, { "Talk to the others locked up there.", "A man in a wheelchair can help with", "the locked office upstairs." } },
    { 0x18, 0, { "Go home and see if your mother", "is all right." }, { "Be ready for anything." } },
    { 0x20, 0, { "Find the Resistance in Shinjuku." }, { "People in bars know a lot. Their", "hideout is guarded by a man who", "wants to see something first." } },
    { 0x27, 0, { "Save the leader of the Resistance." }, { "She was taken by the army. The front", "is watched, so look for another way", "to the plaza." } },
    { 0x2F, 0, { "Face the two men fighting over", "Tokyo." }, { "Gotou leads the army's own. Thorman", "sits in the embassy. Whom you", "believe is up to you." } },
    { 0x33, 0, { "Find your two friends in the", "strange palace." }, { "En-no-Ozuno will explain once all", "three of you stand before him." } },
    { 0x38, 0, { "Bring En-no-Ozuno the water of", "the spring." }, { "It flows far in the northeast, past", "the south gate. Bring it soon after", "he asks, and expect to go twice." } },
    { 0x39, 0, { "Bring back the weapons of the two", "phantasms." }, { "The north gate is open now. You go", "without your two friends this time." } },
    { 0x3A, 0, { "Win your way back to your world." }, { "The east gate is open. Zenki and", "Goki wait there: the last test." } },
    { 0xE2, 0, { "Meet the man who rules Shinjuku." }, { "Ozawa. He puts you off at first, but", "a hooded man below the mall knows", "his secret. Then see him again." } },
    { 0x49, 0, { "Find the strength to beat Ozawa's", "demon god." }, { "Your friend has an idea. Go to the", "Heretic Mansion in the mall, and", "bring a demon with you." } },
    { 0x47, 0, { "Bring down the man who rules", "Shinjuku." }, { "Go back up to Ozawa. This time your", "friend is ready for him." } },
    { 0x46, 0x50, { "Free the man locked up by Ozawa." }, { "He can enter other people's minds,", "and he likes a drink." } },
    { 0x52, 0, { "Help the girl whose voice you", "hear." }, { "The Psychodiver went ahead to", "Shibuya, to the Messians' church." } },
    { 0x57, 0, { "Find out what is behind the", "peace of Roppongi." }, { "The Red Count and the Black Baron", "rule there. A little girl can open", "doors for you." } },
    { 0x63, 0x64, { "Hear out the Messians and the", "Gaians, and choose for yourself." }, { "The church in Shinagawa and the lady", "of Destiny Land each want the other", "side stopped." } },
    { 0xFB, 0, { "Finish what you began between the", "two sides." }, { "Go back to the one who sent you. If", "you took neither side, the other one", "still waits." } },
    { 0x9F, 0, { "Defeat the Heavenly Kings who", "guard Tokyo." }, { "They sit in four mansions; two of", "them are enough. A certain gem opens", "their doors." } },
    { 0x9E, 0, { "Go to the Cathedral and hear what", "comes next." }, { "Your two old friends lead the sides", "there. Who took neither can ask the", "old man in Ginza for the way." } },
    { 0xA6, 0xA2, { "Find a way across the water." }, { "An octopus and a turtle are kept in", "the Cathedral. Both miss the sea." } },
    { 0xC9, 0xCA, { "Settle the fight at the", "government office." }, { "Your friends in the Cathedral know", "of it. Vishnu and Ravana hold the", "highest floor, in Shinjuku." } },
    { -1, 0, { "End the battle for the Cathedral." }, { "One leader waits at the top, one far", "below. Side with one, or stop them", "both." } } };
static const Goal goals2[] = {
    { 0x08, 0, { "Look around Valhalla, then meet", "Okamoto." }, { "Try the places in town: the virtual", "battler, the fortune teller, the", "casino. Then he will find you." } },
    { 0x09, 0, { "Win the final at the Colosseum." }, { "It is the giant building to the", "north. Buy what you need first." } },
    { 0x0C, 0, { "Answer Madam's invitation." }, { "Take the invitation to her mansion,", "and no more than one companion." } },
    { 0x0D, 0, { "Find Hanada for Madam." }, { "He ran off to do his research in", "peace, where demons turned up." } },
    { 0x10, 0x0F, { "Tell Madam what happened." }, { "She waits in her mansion. Somebody", "else will be there to meet you." } },
    { 0x16, 0, { "Save the people of Holytown." }, { "Leave the Center by the west exit.", "The code is 0352. It is freezing, a", "poisonous breath hangs in the air." } },
    { 0x19, 0, { "Save the people of the Factory." }, { "Leave the Center by the south exit.", "The code is 6191. Look into the farm", "and into the mine." } },
    { 0x1B, 0, { "Visit the Arcadia area." }, { "Zayin wants you to see it. Leave the", "Center by the east gate. The code is", "9103." } },
    { 0x1D, 0, { "Go back to the Center." }, { "The Bishop has bad news." } },
    { 0x1E, 0, { "Face the man who calls himself", "the Messiah." }, { "He waits for you in Valhalla, at the", "Colosseum." } },
    { 0x1F, 0, { "Meet the man who sent the note." }, { "He waits behind the temple of Gaia,", "on the first floor of the slums." } },
    { 0x24, 0, { "Find Hiroko and set her free." }, { "Go through the Underworld. The guard", "at the west crossing between", "Valhalla and the Center helps." } },
    { 0x25, 0, { "Take Hiroko back to Mekata." }, { "He waits in Valhalla. Somebody will", "meet you on the way." } },
    { 0xA6, 0, { "Find out what the Center did." }, { "Holytown has thawed. Look at the", "screen in town, then hear Zayin", "speak on the way to the church." } },
    { 0x77, 0, { "Go down below the Grand Church." }, { "Nobody blocks the way any longer,", "but someone is still after you." } },
    { 0x28, 0, { "Find the town in the Underworld." }, { "Take the long lift from the church.", "Shinjuku lies to the southwest." } },
    { 0x29, 0, { "Find out how to help Hiroko." }, { "The shy girl who saw it all works at", "the medicine shop." } },
    { 0x2A, 0, { "Ask the king of the fairies." }, { "Oberon lives here in Shinjuku." } },
    { 0x67, 0, { "Get the sap from Puck." }, { "He plays in the small building to", "the east. Watch your step there." } },
    { 0x2C, 0, { "Bring the sap to Oberon." }, { "He can break the spell with it." } },
    { 0x2D, 0, { "Go to Hiroko." }, { "She is not far from where she left", "you." } },
    { 0x2E, 0, { "Go deeper into the Underworld." }, { "The way leads through Akasaka. An", "old god waits for help in Roppongi." } },
    { 0x35, 0, { "Find the six parts of Prince", "Masakado." }, { "The shrines and old gods around", "Roppongi hold them. Then see the", "Master of the Manor." } },
    { 0x36, 0, { "Bring the Prince to Hiruko." }, { "He knows what is still missing. He", "waits in Roppongi." } },
    { 0x37, 0, { "Open the sealed cave." }, { "Hiruko and the Prince go with you.", "It lies next to a small shrine." } },
    { 0x66, 0, { "Go back to Holytown." }, { "Zayin has made up his mind about the", "Factory." } },
    { 0x3E, 0, { "Meet Zayin at the Factory." }, { "Look for the camp where the workers", "are kept: down through the mine." } },
    { 0x46, 0, { "Climb the watchtower." }, { "A song from up there keeps the", "workers obedient." } },
    { 0x47, 0, { "Open the way to the Abyss in the", "Grand Church." }, { "The altar on the third floor takes", "four dolls. A man on the second one", "has the sleeping doll." } },
    { 0x48, 0, { "Find the one the singer longs for." }, { "Petersen is somewhere in the Abyss,", "to the south." } },
    { 0x49, 0, { "Bring Petersen to Siren." }, { "She sings at the top of the", "watchtower." } },
    { 0x52, 0, { "Stand by Zayin against the Center." }, { "Look at the screen in a town first,", "then see him in Holytown." } },
    { 0x54, 0, { "Reach the Elders of the Center." }, { "Hear the Bishop and the knight in", "the bar: 5261 on the 20th floor,", "2784 on the 22nd." } },
    { 0x53, 0, { "Defeat the Elders." }, { "Heal and save first. More than one", "fight awaits you without a rest." } },
    { 0x68, 0, { "See what happened in Holytown." }, { "Something broke through the ground", "near the Grand Church." } },
    { 0x70, 0, { "Place all seven pillars on their", "altars." }, { "Seven people and places all over the", "world hold them. The altars stand in", "a circle near Roppongi." } },
    { 0x5C, 0, { "Go down into the Abyss." }, { "The circle of altars leads there", "now." } },
    { 0x74, 0, { "Open the gate to Tiphereth." }, { "It takes two keys. Tiamat in Hod has", "one. The other keeper, in Netzach,", "shows up at full moon only." } },
    { 0x79, 0, { "Look around Tiphereth." }, { "Someone in the building without a", "floor will take you to her master." } },
    { 0x5E, 0x7A5F, { "Choose the side you stand on." }, { "Zayin asks first. If you refuse him,", "someone else will ask you in the", "Abyss. You may refuse both." } },
    { 0x64, 0, { "Go to the sleeping dragon." }, { "It lies in the Abyss, near", "Tiphereth." } },
    { 0x5D, 0, { "Find help inside Abaddon." }, { "He swallowed all of Valhalla. Look", "for Mekata in what is left of the", "slums." } },
    { 0x75, 0, { "Defeat Abaddon from within." }, { "What Mekata gave you lays his heart", "bare." } },
    { 0x72, 0, { "Pass the twelve generals in", "Geburah." }, { "The way leads through the Brionac", "passage. One of the twelve can only", "be hurt by guns." } },
    { 0x93, 0, { "Climb the tower of Chokmah." }, { "Go on through the Atziluth passage.", "A crude old demon guards the way", "out." } },
    { 0x7C, 0, { "Look for help in Eden." }, { "Kether Castle will not open for you.", "The way is on the 22nd floor of the", "Center: 3470. Go south there." }, 0x5E },
    { 0x95, 0, { "Get into Kether Castle." }, { "It stands past the tower of Chokmah.", "Its two guards know who you are." } },
    { 0x96, 0, { "Face Lucifer." }, { "He waits on the ninth floor. Heal", "and save before you go up." }, -0x5F },
    { 0xCC, 0, { "Meet Lucifer in his castle." }, { "He waits on the ninth floor." }, 0x5F },
    { 0x65, 0, { "Stop Kuzuryu." }, { "Go to Shinjuku or Roppongi in the", "Underworld and step outside. Steven", "will find you." }, 0x7A },
    { 0x90, 0, { "Find a way to pass for someone", "chosen." }, { "Fury bathes near Binah. Her robe can", "fool even the guards of Eden." }, -0x5E },
    { 0x60, 0, { "Get into Eden." }, { "The way is on the 22nd floor of the", "Center. The code is 3470." }, -0x5E },
    { 0x7B, 0, { "Look for the other half of Satan." }, { "Go south in Eden." }, -0x5E },
    { 0x7D, 0, { "Tell Lucifer what you saw." }, { "Go back up to him in his castle.", "There is no return after that." }, 0x5F },
    { 0xBE, 0, { "Find a way onto the Ark." }, { "Steven can help. Use a terminal, but", "finish everything else first: there", "is no return." }, 0x7A },
    { 0x99, 0, { "Fight your way through the Ark." }, { "Three guards stand between you and", "the control room." }, -0x5E },
    { 0x9B, 0, { "Stop Satan." }, { "He is about to use the Ark." }, -0x5E },
    { -1, 0, { "Stand before the one behind it all." }, { "He hides well: guns and magic hardly", "touch him. Raise your aim, and take", "your time." } } };
// In the order of sideKey in memory.inc
static const Side sides1[] = {
    { "The man behind the drugstore", { "He attacks everyone who comes near,", "and speaks of demons." } },
    { "Ask J.B. about the woman", { "He is often at the disco." } },
    { "Look into Ozawa's building", { "It stands northwest in Shinjuku." } },
    { "The man left in the laboratory", { "He sits in a wheelchair, and demons", "are all around him." } },
    { "Find the man who enters minds", { "Last seen in Shinjuku." } },
    { "The pot that seals demons", { "It is kept somewhere in Roppongi." } },
    { "The girl held in Roppongi", { "She asked for a certain thing that", "would set her free." } },
    { "The cell atop Sugamo Prison", { "An expert in demon fusion may be", "locked up on the highest floor." } },
    { "The beast at Destiny Land", { "It guards the entrance. Something", "from Ueno can calm a mad demon." } },
    { "Ladon under Ueno", { "It lives in the sewers below the", "Gaians' temple, and guards a", "treasure." } },
    { "Stop the robot police", { "Someone woke them up in the old", "police headquarters." } },
    { "The merchant's turtle", { "It longs for the ocean." } },
    { "The Messians' octopus", { "They mean to sacrifice it." } },
    { "Help Vishnu against Ravana", { "They fight at the government office", "in Shinjuku." } },
    { "Bring the Seraphs to the old man", { "He can make something of the three", "of them together." } },
    { "The island in the west", { "Louis Cyphre spoke of it. Only the", "sea leads there from the Cathedral." } } };
static const Side sides2[] = {
    { "Help rebuild the church", { "The priest takes 1000 at a time." } },
    { "Break the spell on Hiroko", { "Only the king of the fairies can.", "Anoon at the medicine shop knows", "how to reach him." } },
    { "Get the sap from Puck", { "He plays in a dungeon to the east." } },
    { "Bring back Prince Masakado", { "His body lies in six parts, each", "with one of the old gods. The Master", "of the Manor can join them." } },
    { "Take Petersen to Siren", { "She sings in the Factory's", "watchtower." } },
    { "The demon who lost his way", { "He joins when there is room in your", "party." } },
    { "The demon who was locked in", { "He joins when there is room in your", "party." } },
    { "Win the dance contest", { "The rave is held at full moon." } },
    { "Free the old gods of Japan", { "They are sealed in the Underworld." } },
    { "Free Amaterasu", { "Her brother asked. She is sealed in", "a cave of the Underworld." } },
    { "Lift the goddess's curse", { "She asked you to set her true self", "free. Go back and agree." } },
    { "Return Fury's robe", { "She lost it while bathing. You may", "want to use it yourself first." } },
    { "Find all the pillars", { "Each belongs on an altar." } } };
enum { M_HOME, M_TALKS, M_ONE, M_GOALS, M_GOAL };
static struct {
    int page, stamp, count, top, talk, from, lines, step, sideSum, listTop, chosen; bool begun;   // chosen: the step (0-99) or side objective (100 and up) being read
    u16 at[MOST_TALKS]; char line[MOST_LINES][WIDE + 1];
} mm = { .stamp = -1 };
static int goalCount(void) { return game ? (int)(sizeof goals2 / sizeof goals2[0]) : (int)(sizeof goals1 / sizeof goals1[0]); }
static const Goal *goalOf(int i) { return game ? goals2 + i : goals1 + i; }
static const Side *sideOf(int i) { return game ? sides2 + i : sides1 + i; }
static bool goalHere(int i) { int o = goalOf(i)->only; return !o || (o > 0 ? game_flag(o) : !game_flag(-o)); }
static bool goalDone(int i) { const Goal *g = goalOf(i); if (game && g->flag == 0x90 && game_flag(0x7A) && !game_flag(0x65)) return false;   // the robe can be had before Kuzuryu
    return goalHere(i) && g->flag >= 0 && (game_flag(g->flag) || (g->other && game_flag(g->other & 255)) || (g->other > 255 && game_flag(g->other >> 8))); }
static void memForget(void) { mm.stamp = -1; mm.page = M_HOME; mm.top = mm.talk = mm.from = mm.listTop = 0; }
// Looks for changes; true if the picture is out of date
static bool memLook(void) {
    if (memForgetSoon) { memForgetSoon = false; memForget(); }
    int used, stamp, step = 0, sum = 0; const u8 *d = game_memories(&used, &stamp);
    for (int i = 0; i < goalCount(); i++) if (goalDone(i)) step = i + 1;
    if (step >= goalCount()) step = goalCount() - 1;
    while (step < goalCount() - 1 && !goalHere(step)) step++;
    for (int i = 0; game_side(i) >= 0; i++) sum = sum * 3 + game_side(i);
    bool begun = game_begun(), old = stamp != mm.stamp || step != mm.step || sum != mm.sideSum || begun != mm.begun;
    if (stamp != mm.stamp) {
        int n = 0;
        for (int p = 0; p + 5 <= used && n < MOST_TALKS; ) { int size = d[p] | d[p + 1] << 8; if (size < 5) break; mm.at[n++] = p; p += size; }
        for (int i = 0; i < n / 2; i++) { u16 t = mm.at[i]; mm.at[i] = mm.at[n - 1 - i]; mm.at[n - 1 - i] = t; }   // the newest first
        mm.count = n; mm.top = mm.talk = mm.from = 0; if (mm.page == M_ONE) mm.page = M_TALKS;
    }
    mm.stamp = stamp; mm.step = step; mm.sideSum = sum; mm.begun = begun;
    return old;
}
// Who speaks: the name before a colon at the start. Returns where the words begin
static int memWho(const u8 *d, int size, char *who, int room) {
    int i = 0;
    while (i < size && (d[i] == '\'' || d[i] == ' ')) i++;
    for (int k = i; k < size && k < i + 24; k++) {
        if (d[k] == ':' && k > i) {
            int n = k - i < room - 1 ? k - i : room - 1; memcpy(who, d + i, n); who[n] = 0;
            for (k++; k < size && (d[k] == ' ' || d[k] == 10); k++) { }
            return k;
        }
        if (d[k] < 32 || strchr(".,!?", d[k])) break;
    }
    snprintf(who, room, "Event"); return i;
}
static void memTitle(int i, char *who, char *where, int *from, const u8 **text, int *size) {
    int used, stamp; const u8 *d = game_memories(&used, &stamp) + mm.at[i];
    *size = (d[0] | d[1] << 8) - 5; *text = d + 5;
    *from = memWho(*text, *size, who, 24); game_place_name(d[4], where, 24);
}
// The words in lines of the lower screen's width: the games' own line ends become spaces, a new page starts a new line
static int memWrap(const u8 *d, int size, char out[][WIDE + 1], int most) {
    int n = 0, len = 0, i = 0; bool answer = false;
    out[0][0] = 0;
    while (i < size && n < most) {
        int c = d[i];
        if (c == 1) { if (len) { n++; len = 0; if (n >= most) break; } strcpy(out[n], "> "); len = 2; answer = true; i++; continue; }
        if (c == 12 && !answer && len && !strchr(".!?:)-", out[n][len - 1])) { i++; continue; }   // the sentence goes on over the page
        if (c == 12 || (c == 10 && answer)) { if (len) { n++; len = 0; if (n < most) out[n][0] = 0; } answer = false; i++; continue; }
        if (c == ' ' || c == 10) { i++; continue; }
        int k = i; while (k < size && d[k] > 32) k++;
        if (k == i) { i++; continue; }
        int word = k - i; bool space = len && !(answer && len == 2);
        if (len && len + space + word > WIDE) { n++; len = 0; if (n >= most) break; space = false; }
        if (word > WIDE) word = WIDE;
        if (space) out[n][len++] = ' ';
        memcpy(out[n] + len, d + i, word); len += word; out[n][len] = 0; i += word;
    }
    return len && n < most ? n + 1 : n;
}
static void memBox(Box b) { if (game) skinFrame(b, false); else blackWindow(b); }
static int memRows(int *rows) {   // the list below the objective: -1 a heading, -2 "none yet", -3 "Done", then side objectives (100 and up) and steps done
    int n = 0, sides = 0;
    rows[n++] = -1;
    for (int state = 1; state <= 2; state++) for (int i = 0; game_side(i) >= 0; i++) if (game_side(i) == state) { rows[n++] = 100 + i; sides++; }
    if (!sides) rows[n++] = -2;
    if (mm.step) rows[n++] = -3;
    for (int i = mm.step - 1; i >= 0; i--) if (goalHere(i)) rows[n++] = i;
    return n;
}
static void drawMemories(void) {
    const u32 white = full(0x739C), grey = C2D_Color32(156, 160, 166, 255), dim = C2D_Color32(118, 124, 130, 255), rule = game ? C2D_Color32(90, 106, 112, 255) : C2D_Color32(70, 74, 90, 255);
    const int up = game ? -3 : 0; const Goal *now = goalOf(mm.step); char who[24], where[24], s[24]; const u8 *d; int size, from;
    if (!mm.begun) return;
    if (mm.page == M_HOME) {
        const Box a = { 0, 0, 320, 68 }, b = { 0, 68, 320, 124 };
        memBox(a); memBox(b);
        say("Objective", 14, 11 + up, WARM, 0, true); say(">", 306, 11 + up, WARM, 1, true);
        for (int i = 0; i < 2; i++) if (now->text[i]) say(now->text[i], 14, 30 + 16 * i + up, white, 0, true);
        say("Recent memories", 14, 79 + up, WARM, 0, true);
        if (!mm.count) { say("Nothing yet.", 14, 99 + up, dim, 0, true); return; }
        say(">", 306, 79 + up, WARM, 1, true);
        memTitle(0, who, where, &from, &d, &size);
        say(who, 14, 99 + up, white, 0, true); say(where, 306, 99, grey, 1, false);
        C2D_DrawRectSolid(14, 111, 0.4f, 292, 1, rule);
        int n = memWrap(d + from, size - from, mm.line, 5);   // how it began; the rest is a touch away
        for (int i = 0; i < n && i < 4; i++) say(mm.line[i], 14, 119 + 16 * i + up, mm.line[i][0] == '>' ? WARM : white, 0, true);
        return;
    }
    const Box head = { 0, 0, 320, 28 }, body = { 0, 28, 320, 164 };
    memBox(head); memBox(body);
    say("<", 14, 10, WARM, 0, false); say("Back", 26, 10 + up, WARM, 0, true);
    if (mm.page == M_TALKS) {
        say("Recent memories", 306, 10 + up, white, 1, true);
        for (int i = 0; i < 5 && mm.top + i < mm.count; i++) {
            int y = 34 + 26 * i; static char first[2][WIDE + 1];
            memTitle(mm.top + i, who, where, &from, &d, &size); first[0][0] = 0; memWrap(d + from, size - from, first, 1);
            say(who, 14, y + 3 + up, white, 0, true); say(where, 306, y + 3, grey, 1, false); say(first[0], 14, y + 14, dim, 0, false);
            C2D_DrawRectSolid(14, y + 25, 0.4f, 292, 1, rule);
        }
        snprintf(s, sizeof s, "%d of %d", mm.top / 5 + 1, (mm.count + 4) / 5);
        say("Newer", 14, 174 + up, mm.top ? WARM : dim, 0, true); say(s, 160, 174, grey, 0.5f, false); say("Older", 306, 174 + up, mm.top + 5 < mm.count ? WARM : dim, 1, true);
    } else if (mm.page == M_ONE) {
        memTitle(mm.talk, who, where, &from, &d, &size); mm.lines = memWrap(d + from, size - from, mm.line, MOST_LINES);
        say(who, 160, 10 + up, white, 0.5f, true); say(where, 306, 10, grey, 1, false);
        for (int i = 0; i < 7 && mm.from + i < mm.lines; i++) say(mm.line[mm.from + i], 14, 42 + 17 * i + up, mm.line[mm.from + i][0] == '>' ? WARM : white, 0, true);
        C2D_DrawRectSolid(14, 165, 0.4f, 292, 1, rule);
        bool more = mm.from + 7 < mm.lines, less = mm.from > 0;
        say(less ? "Up" : "Newer", 14, 174 + up, less || mm.talk ? WARM : dim, 0, true);
        if (mm.lines > 7) { snprintf(s, sizeof s, "%d of %d", mm.from / 7 + 1, (mm.lines + 6) / 7); say(s, 160, 174, grey, 0.5f, false); }
        say(more ? "More" : "Older", 306, 174 + up, more || mm.talk + 1 < mm.count ? WARM : dim, 1, true);
    } else if (mm.page == M_GOALS) {
        const Box hint = { 226, 34, 80, 22 }; int rows[96], n = memRows(rows);
        say("Objectives", 306, 10 + up, white, 1, true);
        say("Now", 14, 40, grey, 0, false); skinFrame(hint, false); say("Hint", 266, 41 + up, WARM, 0.5f, true);
        for (int i = 0; i < 2; i++) if (now->text[i]) say(now->text[i], 14, 58 + 15 * i + up, white, 0, true);
        C2D_DrawRectSolid(14, 88, 0.4f, 292, 1, rule);
        for (int i = 0; i < 5 && mm.listTop + i < n; i++) {
            int r = rows[mm.listTop + i], y = 94 + 16 * i;
            if (r == -1) say("Side objectives", 14, y + up, WARM, 0, true); else if (r == -3) say("Done", 14, y + up, WARM, 0, true);
            else if (r == -2) say("None yet. Listen to people.", 14, y + up, dim, 0, true);
            else if (r >= 100) { bool done = game_side(r - 100) == 2; say(sideOf(r - 100)->text, 14, y + up, done ? dim : white, 0, true); if (done) say("Done", 306, y + 1, dim, 1, false); }
            else { const Goal *g = goalOf(r); snprintf(mm.line[0], sizeof mm.line[0], "%s%s%s", g->text[0], g->text[1] ? " " : "", g->text[1] ? g->text[1] : ""); if (strlen(g->text[0]) + (g->text[1] ? strlen(g->text[1]) + 1 : 0) > WIDE) strcpy(mm.line[0] + WIDE - 2, ".."); say(mm.line[0], 14, y + up, dim, 0, true); }
        }
        if (n > 5) {
            snprintf(s, sizeof s, "%d of %d", mm.listTop / 5 + 1, (n + 4) / 5);
            say("Up", 14, 176 + up, mm.listTop ? WARM : dim, 0, true); say(s, 160, 176, grey, 0.5f, false); say("More", 306, 176 + up, mm.listTop + 5 < n ? WARM : dim, 1, true);
        }
    } else {
        bool side = mm.chosen >= 100; const char *const *hint = side ? sideOf(mm.chosen - 100)->hint : goalOf(mm.chosen)->hint;
        say(side ? "Side objective" : "Objective", 306, 10 + up, white, 1, true);
        if (side) say(sideOf(mm.chosen - 100)->text, 14, 46 + up, white, 0, true);
        else for (int i = 0; i < 2; i++) if (goalOf(mm.chosen)->text[i]) say(goalOf(mm.chosen)->text[i], 14, 46 + 17 * i + up, white, 0, true);
        C2D_DrawRectSolid(14, 84, 0.4f, 292, 1, rule);
        say("Hint", 14, 94, grey, 0, false);
        for (int i = 0; i < 3; i++) if (hint[i]) say(hint[i], 14, 110 + 17 * i + up, WARM, 0, true);
    }
}
static void touchMemories(touchPosition t) {
    bool left = t.px < 100, right = t.px >= 220;
    if (!mm.begun) return;
    if (mm.page == M_HOME) { if (t.py < 68) { mm.page = M_GOALS; mm.listTop = 0; } else if (mm.count) { mm.page = M_TALKS; mm.top = 0; } return; }
    if (t.py < 28) { mm.page = mm.page == M_ONE ? M_TALKS : mm.page == M_GOAL ? M_GOALS : M_HOME; return; }
    if (mm.page == M_TALKS) {
        if (t.py >= 164) { if (left && mm.top) mm.top -= 5; else if (right && mm.top + 5 < mm.count) mm.top += 5; }
        else if (t.py >= 34 && mm.top + (t.py - 34) / 26 < mm.count) { mm.talk = mm.top + (t.py - 34) / 26; mm.from = 0; mm.page = M_ONE; }
    } else if (mm.page == M_ONE && t.py >= 160) {
        if (left) { if (mm.from) mm.from -= 7; else if (mm.talk) mm.talk--; }
        else if (right) { if (mm.from + 7 < mm.lines) mm.from += 7; else if (mm.talk + 1 < mm.count) { mm.talk++; mm.from = 0; } }
        mm.top = mm.talk / 5 * 5;
    } else if (mm.page == M_GOALS) {
        int rows[96], n = memRows(rows);
        if (t.py < 88) { if (t.px >= 220) { mm.chosen = mm.step; mm.page = M_GOAL; } }
        else if (t.py >= 174) { if (left && mm.listTop) mm.listTop -= 5; else if (right && mm.listTop + 5 < n) mm.listTop += 5; }
        else { int i = mm.listTop + (t.py - 92) / 16; if (t.py >= 92 && i < n && rows[i] >= 0) { mm.chosen = rows[i]; mm.page = M_GOAL; } }
    }
}
