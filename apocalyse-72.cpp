/* APOCALYPSE v2 - Dev-C++ (Windows only)
   3 disasters (random order) x 4 levels, 2 attempts per level.
   Timer: 18 real minutes = 72 game hours (1 min = 4 hours).        */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <time.h>
#include <windows.h>

#define RED 12
#define GREEN 10
#define YELLOW 14
#define WHITE 15
#define CYAN 11
#define PX 72                 /* column of the status panel      */
#define SEC_PER_HOUR 15.0     /* 60 s / 4 hours = 15 s per hour  */
#define CLAMP(v) if ((v) > 100) (v) = 100

/* question, 3 options (option 0 is the right one), food/water change per option, explanation */
typedef struct { const char *q, *o[3]; int f[3], w[3]; const char *why; } Level;

const char *dname[3] = {"THE EARTHQUAKE", "THE FLOOD", "THE SNOWSTORM"};

Level lv[3][4] = {
 {  /* EARTHQUAKE */
  {"The shaking stops. Your flat is cracked but still standing. What do you do first?",
   {"Grab water, food and a torch, then leave by the stairs",
    "Take the lift to get out fast and leave your supplies behind",
    "Stay inside and wait, you are sure help is coming"},
   {-5,-30,-15}, {-5,-30,-15}, "Take supplies first and use the stairs. Lifts can jam in aftershocks."},
  {"At the relief camp you have 6 bottles of water for 3 days. How do you use them?",
   {"Ration it: small sips through the day and save the rest",
    "Drink as much as you like today, tomorrow will sort itself out",
    "Wash your hands and clothes with it to stay clean"},
   {0,0,0}, {-10,-40,-35}, "Water is your scarcest resource, so ration it from the start."},
  {"Day 2: food is running low and the tap water looks cloudy. What now?",
   {"Eat perishable food first, keep tins for later and boil the tap water",
    "Drink the cloudy water as it is, you are very thirsty",
    "Throw away the tins and wait for a food drop"},
   {-10,-5,-35}, {-5,-35,0}, "Perishables first, tins later, and always purify water."},
  {"A radio says rescue will be at the school field 2 km away at dawn. What do you do?",
   {"Rest, keep some food and water for the walk and leave in daylight",
    "Eat and drink everything tonight to keep your strength up",
    "Walk there now in the dark to be sure of a place"},
   {-8,-35,-15}, {-8,-35,-15}, "Save supplies for the journey and travel in daylight."}
 },
 {  /* FLOOD */
  {"The river has burst its banks and water is rising in your street. You can carry one bag. What goes in?",
   {"Bottled water, dry food, a torch and a phone in a waterproof bag",
    "Your TV, laptop and some clothes",
    "Nothing, you will buy what you need later"},
   {-5,-25,-20}, {-5,-25,-20}, "Pack survival essentials, not belongings."},
  {"You are stuck on a roof with 4 bottles of water and it starts to rain. What do you do?",
   {"Collect rainwater in clean containers and keep the bottles as backup",
    "Drink the floodwater, it is still water",
    "Use the bottled water to wash the mud off"},
   {0,-10,0}, {10,-30,-35}, "Rainwater is safe to collect. Floodwater carries sewage and disease."},
  {"A rescue boat can take you but only one bag. Which supplies do you keep?",
   {"Water and light, high-energy food like nuts and biscuits",
    "Heavy tins of food and a can opener only",
    "Nothing, rescuers will feed you"},
   {-5,-10,-30}, {-5,-25,-30}, "Water and light, high-energy food give the most survival per kilo."},
  {"The shelter is crowded and you have 6 food packs for 2 days. What do you do?",
   {"Split the packs into small meals and share fairly",
    "Eat 3 packs now, you are starving",
    "Trade all your food for a phone charger"},
   {-10,-35,-35}, {0,0,0}, "Rationing and sharing keep everyone going longer."}
 },
 {  /* SNOWSTORM */
  {"A snowstorm cuts the power for days and the pipes may freeze. What do you do first?",
   {"Fill containers with water now and keep the tins in the warm room",
    "Wait, the taps will keep working",
    "Use your water for a hot bath to warm up"},
   {-5,-5,0}, {-5,-30,-35}, "Store water before the pipes freeze and keep food from freezing."},
  {"It is -8 C tonight and the cold makes your body burn more energy. How do you handle food?",
   {"Eat small high-energy meals regularly through the day",
    "Skip meals to save food for later",
    "Eat everything in one big meal tonight"},
   {-10,-20,-40}, {0,-10,0}, "Your body needs steady fuel to stay warm."},
  {"Your water bottles have frozen solid. What do you do?",
   {"Keep them inside your coat, or melt snow by boiling it",
    "Eat snow to quench your thirst",
    "Do without water until it thaws"},
   {0,0,0}, {-5,-30,-35}, "Eating snow lowers your body temperature. Use body heat or boil it."},
  {"The snow plough is 6 hours away and half your supplies are gone. What do you do?",
   {"Stay put, wear layers, signal with a torch and share rations",
    "Walk to town in the storm",
    "Burn furniture in your closed room for heat"},
   {-8,-30,-25}, {-8,-30,-25}, "Stay warm and visible. Fires in closed rooms cause carbon monoxide poisoning."}
 }
};

double food, water, health, hrs;
DWORD last;
int cur;
char reason[300];
volatile int beeping = 0;
HANDLE hb = NULL;

void col(int c) { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c); }

void at(int x, int y)
{
    COORD p;
    p.X = (SHORT)x; p.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), p);
}

/* prints text wrapped to width w, returns the next free row */
int wrap(int x, int y, int w, const char *t)
{
    char wd[80];
    int c = 0, i = 0, n;
    at(x, y);
    while (t[i])
    {
        n = 0;
        while (t[i] && t[i] != ' ') wd[n++] = t[i++];
        wd[n] = 0;
        while (t[i] == ' ') i++;
        if (c + n > w) { at(x, ++y); c = 0; }
        printf("%s ", wd);
        c += n + 1;
    }
    return y + 1;
}

/* ---------- continuous beep in its own thread ---------- */
DWORD WINAPI beeper(LPVOID p)
{
    while (beeping) { Beep(900, 120); Sleep(800); }
    return 0;
}
void beepStart(void) { beeping = 1; hb = CreateThread(NULL, 0, beeper, NULL, 0, NULL); }
void beepStop(void)
{
    beeping = 0;
    if (hb) { WaitForSingleObject(hb, 2000); CloseHandle(hb); hb = NULL; }
}

/* ---------- right-hand status panel ---------- */
void bar(int y, double v)
{
    int i, n;
    if (v < 0) v = 0;
    n = (int)(v / 5 + 0.5);
    at(PX, y); col(WHITE); printf("[");
    col(v > 50 ? GREEN : v > 25 ? YELLOW : RED);
    for (i = 0; i < 20; i++) printf("%c", i < n ? 219 : 176);
    col(WHITE); printf("] %3d%% %s", (int)(v + 0.5), v < 25 ? "LOW!" : "    ");
}

/* advances the clock and redraws the panel; returns 1 when time is up */
int status(void)
{
    DWORD t = GetTickCount();
    double rem;
    hrs += (t - last) / 1000.0 / SEC_PER_HOUR;
    last = t;
    if (hrs >= 72) { strcpy(reason, "Time ran out. The 72 hours are over."); return 1; }
    rem = 72 - hrs;
    col(CYAN);  at(PX, 1); printf("====== SURVIVAL STATUS ======");
    col(WHITE); at(PX, 3); printf("TIME LEFT   (Disaster %d of 3)", cur + 1);
    bar(4, rem / 72 * 100);
    col(WHITE); at(PX, 5); printf("%2d hrs %02d min left   ", (int)rem, (int)((rem - (int)rem) * 60));
    at(PX, 7);  printf("FOOD");  bar(8, food);
    col(WHITE); at(PX, 10); printf("WATER"); bar(11, water);
    col(WHITE); at(PX, 13); printf("HEALTH"); bar(14, health);
    return 0;
}

/* waits for a key in lo..hi (any key if lo==0) while the clock runs; -1 = time up */
int key(char lo, char hi)
{
    int c;
    for (;;)
    {
        if (status()) return -1;
        if (_kbhit())
        {
            c = _getch();
            if (!lo || (c >= lo && c <= hi)) return c;
        }
        Sleep(100);
    }
}

/* ---------- screens ---------- */
void banner(const char *t)
{
    system("cls");
    col(RED);
    at(15, 5); printf("===========================================================");
    at(17, 6); printf("%s", t);
    at(15, 7); printf("===========================================================");
}

int over(const char *why)
{
    beepStop();
    banner("G A M E   O V E R");
    col(WHITE); wrap(15, 10, 70, why);
    return 0;
}

int draw(Level *L, int o[], int d, int l, int left)
{
    int i, y;
    char s[200];
    system("cls");
    col(RED);   at(2, 1); printf("DISASTER %d/3: %s  -  LEVEL %d/4", cur + 1, dname[d], l + 1);
    col(WHITE); y = wrap(2, 3, 66, L->q) + 1;
    col(YELLOW);
    for (i = 0; i < 3; i++) { sprintf(s, "%d. %s", i + 1, L->o[o[i]]); y = wrap(2, y, 66, s); }
    col(CYAN); at(2, y + 1); printf("Attempts left: %d     Your choice (1-3): ", left);
    return y + 3;
}

/* returns 1 = survived everything, 0 = game over, 2 = exit */
int play(void)
{
    int ord[3] = {0, 1, 2}, o[3], d, l, a, i, j, t, k, y, ok, dmg;
    Level *L;

    for (i = 2; i > 0; i--) { j = rand() % (i + 1); t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    hrs = 0; last = GetTickCount(); beepStart();

    for (cur = 0; cur < 3; cur++)
    {
        d = ord[cur]; food = water = health = 100;
        for (l = 0; l < 4; l++)
        {
            L = &lv[d][l];
            for (i = 0; i < 3; i++) o[i] = i;
            for (i = 2; i > 0; i--) { j = rand() % (i + 1); t = o[i]; o[i] = o[j]; o[j] = t; }

            for (a = 2, ok = 0; a > 0 && !ok; a--)       /* 2 attempts */
            {
                y = draw(L, o, d, l, a);
                k = key('1', '3');
                if (k < 0) return over(reason);
                k = o[k - '1'];
                food += L->f[k]; water += L->w[k]; CLAMP(food); CLAMP(water);
                ok = (k == 0);
                dmg = (ok ? 0 : 20) + ((food < 25 || water < 25) ? 5 : 0);   /* wrong choice and starving hurt */
                health -= dmg;

                col(ok ? GREEN : RED);
                at(2, y); printf("%s  Food %+d   Water %+d   Health %+d", ok ? "CORRECT!" : "WRONG!", L->f[k], L->w[k], -dmg);
                if (ok) y = wrap(2, y + 1, 66, L->why);
                if (food <= 0 || water <= 0 || health <= 0) { Sleep(2000); return over("Your health, food or water ran out. You did not survive."); }
                if (!ok && a == 1)
                {
                    sprintf(reason, "You chose wrong twice. %s", L->why);
                    Sleep(2000); return over(reason);
                }
                col(CYAN); at(2, y + 2);
                printf(ok ? "Press any key to continue..." : "Think about your resources and try again. Press any key...");
                if (key(0, 0) < 0) return over(reason);
            }
        }
        beepStop();
        banner("CONGRATULATIONS, YOU SURVIVED THIS DISASTER");
        col(WHITE);
        if (cur == 2) { wrap(15, 10, 70, "You survived all 3 disasters. Well done, survivor!"); return 1; }
        at(15, 10); printf("1. CONTINUE TO THE NEXT DISASTER");
        at(15, 11); printf("2. EXIT GAME");
        do k = _getch(); while (k != '1' && k != '2');
        if (k == '2') return 2;
        last = GetTickCount(); beepStart();
    }
    return 1;
}

int main(void)
{
    int r;
    char c = 'n';
    CONSOLE_CURSOR_INFO ci = {100, FALSE};

    system("mode con: cols=110 lines=32");
    system("title APOCALYPSE");
    SetConsoleOutputCP(437);
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &ci);
    srand((unsigned)time(NULL));

    banner("A P O C A L Y P S E");
    col(WHITE);
    at(15, 10); printf("- 3 disasters in random order, 4 levels each.");
    at(15, 11); printf("- Choose 1, 2 or 3. You get 2 attempts per level.");
    at(15, 12); printf("- Wrong choices cost food, water and health. Use them wisely!");
    at(15, 13); printf("- You have 18 minutes in total (1 minute = 4 hours).");
    at(15, 14); printf("- Two wrong choices, no supplies or no time = GAME OVER.");
    col(CYAN); at(15, 17); printf("Press any key to begin...");
    _getch();

    do
    {
        r = play();
        if (r == 2) break;
        col(CYAN); at(15, 16); printf("Play again? (Y/N): ");
        do c = (char)_getch(); while (c != 'y' && c != 'Y' && c != 'n' && c != 'N');
    } while (c == 'y' || c == 'Y');

    system("cls");
    col(WHITE);
    printf("Thanks for playing!\n");
    return 0;
}
