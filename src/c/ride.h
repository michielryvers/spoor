// One tick is 40 ms. The weather source can answer before or after iRail.
#define SKY GColorFromHEX(0x55AAFF)
#define TEAL GColorFromHEX(0x005555)
#define GOLD GColorFromHEX(0xFFAA00)
#define PEACH GColorFromHEX(0xFFAA55)
#define LILAC GColorFromHEX(0xAAAAFF)
#define VIOLET GColorFromHEX(0x5500AA)
enum { UNKNOWN_SKY, SUNNY, PARTIAL, GREY, DRIZZLE, RAIN, FLURRY, SNOW, SLEET };
enum { DAWN, DAY, NOON, DUSK, NIGHT };
enum { WINTER, SPRING, SUMMER, AUTUMN };
static GBitmap *coach,*town;
static int town_resource;
static int model,phase,season,weather;
typedef struct {int32_t stamp,code,rise,set;} Sky;

static void lighting(Sky sky){
  time_t now=time(NULL);
  struct tm *local=localtime(&now);
  int minute=local->tm_hour*60+local->tm_min;
  season=((local->tm_mon+1)%12)/3;
  // Approximate Belgian daylight when the provider omits solar times.
  int swing=125*sin_lookup((local->tm_yday-80)*TRIG_MAX_ANGLE/365)/TRIG_MAX_RATIO;
  int noon=12*60+40+(local->tm_isdst>0?60:0);
  int rise=noon-365-swing, set=noon+365+swing;
  weather=UNKNOWN_SKY;
  if(now>=sky.stamp && now-sky.stamp<3600){
    weather=sky.code;
    if(sky.rise>now-86400 && sky.set<now+86400 && sky.set>sky.rise){
      rise=minute+(sky.rise-now)/60;
      set=minute+(sky.set-now)/60;
      noon=(rise+set)/2;
    }
  }
  phase=minute<rise-35 || minute>set+35?NIGHT:minute<rise+45?DAWN:
    minute>set-45?DUSK:minute>=noon-90 && minute<=noon+90?NOON:DAY;
}

static void update_sky(int code,int32_t rise,int32_t set){
  Sky sky={time(NULL),code,rise,set};
  if(code || rise || set)persist_write_data(2,&sky,sizeof sky);
  else persist_delete(2);
  lighting(sky);
}

static void clear_scene(void){
  if(coach)gbitmap_destroy(coach);
  if(town)gbitmap_destroy(town);
  coach=town=NULL;
  town_resource=0;
}
static void scene(int train){
  static const int trains[]={RESOURCE_ID_MS96,RESOURCE_ID_DESIRO,RESOURCE_ID_M7};
  clear_scene();
  model=train;
  coach=gbitmap_create_with_resource(trains[model]);
}
static void next_scene(void){
  Sky sky={0};
  persist_read_data(2,&sky,sizeof sky);
  lighting(sky);
  int n=persist_exists(1)?persist_read_int(1):time_ms(NULL,NULL);
  scene(n%3);
  persist_write_int(1,(n+1)%3);
}
static void stroke(GContext *ctx,int x,int y,int u,int v,GColor color){
  graphics_context_set_stroke_color(ctx,color);
  graphics_draw_line(ctx,GPoint(x,y),GPoint(u,v));
}
static void cloud(GContext *ctx,int x,int y,int s,GColor ink){
  circle(ctx,x+12*s,y-2*s,6*s,ink);
  circle(ctx,x+21*s,y-4*s,9*s,ink);
  circle(ctx,x+31*s,y-1*s,6*s,ink);
  box(ctx,x,y,43*s,6*s,3*s,ink);
}
static void sky_view(GContext *ctx,int t){
  bool dark=phase==NIGHT, grey=weather>=GREY;
  bool low=phase==DAWN || phase==DUSK;
  GColor top=dark?NAVY:grey?GColorDarkGray:phase==DAWN?LILAC:
    phase==DUSK?VIOLET:phase==NOON?BLUE:SKY;
  GColor mid=dark?GColorFromHEX(0x0000AA):grey?GColorLightGray:
    phase==DAWN?GColorFromHEX(0xFFAAAA):phase==DUSK?GColorFromHEX(0xFF5555):SKY;
  box(ctx,0,0,260,175,0,top);
  box(ctx,0,48,260,96,0,mid);
  box(ctx,0,79,260,60,0,dark?BLUE:grey?WHITE:low?PEACH:AQUA);
  if(dark && !grey){
    for(int i=0;i<22;i++){
      int x=(i*79+23)%260,y=(i*i*13+17)%78;
      box(ctx,x,y,2,2,0,WHITE);
      if((t+i*7)%48<6)box(ctx,x-1,y,5,1,0,AQUA);
    }
    circle(ctx,177,30,16,WHITE);
    circle(ctx,184,26,14,NAVY);
  }else if(!grey){
    int x=phase==DAWN?72:phase==NOON?130:184;
    int y=low?86:phase==NOON?36:55;
    if(phase==NOON){
      for(int i=0;i<12;i++){
        int angle=i*TRIG_MAX_ANGLE/12+t*100;
        int a=cos_lookup(angle),b=sin_lookup(angle);
        stroke(ctx,x+a*26/TRIG_MAX_RATIO,y+b*26/TRIG_MAX_RATIO,
          x+a*31/TRIG_MAX_RATIO,y+b*31/TRIG_MAX_RATIO,SUN);
      }
    }
    circle(ctx,x,y,low?23:20,SUN);
    if(low)box(ctx,x-24,y+5,48,3,0,PEACH);
  }
  if(grey){
    for(int i=0;i<5;i++){
      cloud(ctx,i*85-(t%85)-35,40+(i%2)*6,2,dark?GColorDarkGray:GColorLightGray);
      cloud(ctx,i*82-(2*t%82)-36,21+(i%2)*5,2,dark?NAVY:GColorDarkGray);
    }
  }else{
    int n=weather==PARTIAL?5:2;
    for(int i=0;i<n;i++)cloud(ctx,270-(t/2+68+i*137)%360,
      59+i*11%21,weather==PARTIAL?2:1,dark?BLUE:low?GColorFromHEX(0xFFAAAA):WHITE);
  }
}

static void glint(GContext *ctx,int x,int t){
  if(x < -25 || x > 285 || (weather>=GREY && phase!=NIGHT))return;
  static const GPoint lights[]={{0,49},{17,65},{-20,79},{0,60},{20,79}};
  int beat=t%17;
  if(beat>8)return;
  GPoint p=lights[t/17%5];
  int a=x+p.x-2,b=p.y-2,r=beat<4?beat:8-beat;
  GColor c=phase==NIGHT?SUN:WHITE;
  box(ctx,a-r,b,2*r+1,1,0,c);
  box(ctx,a,b-r,1,2*r+1,0,c);
}

static void country(GContext *ctx,int t,int distance){
  bool dark=phase==NIGHT,frost=weather==SNOW||weather==FLURRY;
  GColor hill=dark?NAVY:frost?LILAC:season==AUTUMN?GOLD:
    season==WINTER?GColorLightGray:GColorFromHEX(0xAAFF55);
  GColor field=dark?GColorBlack:frost?WHITE:season==AUTUMN?GColorFromHEX(0xAA5500):
    season==WINTER?TEAL:GColorFromHEX(0x00AA55);
  box(ctx,0,96,260,78,0,field);
  for(int i=0;i<5;i++)circle(ctx,i*112-distance/9%112,163,84,hill);
  for(int i=0;i<5;i++)circle(ctx,i*96-distance/6%96,169,78,field);
  static const int towns[]={RESOURCE_ID_WINTER_TOWN,RESOURCE_ID_SPRING_TOWN,
    RESOURCE_ID_SUMMER_TOWN,RESOURCE_ID_AUTUMN_TOWN};
  int resource=dark?RESOURCE_ID_NIGHT_TOWN:frost?RESOURCE_ID_SNOW_TOWN:towns[season];
  if(town_resource!=resource){
    if(town)gbitmap_destroy(town);
    town=gbitmap_create_with_resource(resource);
    town_resource=resource;
  }
  int offset=(distance/3+500)%520;
  graphics_context_set_compositing_mode(ctx,GCompOpSet);
  for(int x=-offset;x<260;x+=520){
    if(town)graphics_draw_bitmap_in_rect(ctx,town,GRect(x,42,520,60));
    glint(ctx,x+75,t);
  }
  graphics_context_set_compositing_mode(ctx,GCompOpAssign);
  box(ctx,0,102,260,14,0,dark?NAVY:weather>=GREY?BLUE:SKY);
  for(int i=0;i<22;i++){
    int x=(i*41+270-(distance/3)%270)%270-10;
    int y=103+(i*7)%11;
    box(ctx,x,y,3+(i+t/3)%8,1,0,dark?(i%4?BLUE:GOLD):i%2?AQUA:WHITE);
  }
  GColor hedge=frost?WHITE:dark?NAVY:TEAL;
  box(ctx,0,124,260,8,0,hedge);
  for(int i=0;i<9;i++){
    int x=i*36-distance%36;
    circle(ctx,x,125,9,hedge);
    circle(ctx,x+11,124,7,hedge);
    circle(ctx,x+23,128,10,hedge);
    if(!dark && !frost){
      box(ctx,x,139,17,2,0,hill);
      box(ctx,x+14,151,8,2,0,hill);
      box(ctx,x+9,145,3,3,0,season==SPRING?WHITE:GOLD);
    }
  }
  if(weather<GREY && !dark){
    for(int j=0;j<3;j++){
      int x=(t+51+j*13)%300-20,y=36+(j==1?0:7),wing=(t+j*2)%12<6?3:-2;
      stroke(ctx,x-4,y-wing,x,y,NAVY);stroke(ctx,x,y,x+4,y-wing,NAVY);
    }
  }
}
static void precipitation(GContext *ctx,int t){
  if(weather<DRIZZLE)return;
  int n=(weather==RAIN||weather==SNOW)?56:30;
  for(int i=0;i<n;i++){
    bool flake=weather==SNOW||weather==FLURRY||(weather==SLEET&&i%2);
    int speed=flake?1+i%3:7+i%5;
    int y=(i*61+t*speed)%174;
    int x=270-(i*97+t*(flake?1+i%2:4))%280;
    if(flake){
      x+=sin_lookup((t+i)*2000)*4/TRIG_MAX_RATIO;
      circle(ctx,x,y,i%4?1:2,WHITE);
    }else stroke(ctx,x,y,x-3,y+7,phase==NIGHT?SKY:AQUA);
  }
}
static void landscape(GContext *ctx,int t,int exit_frame){
  int distance=t<26?t*2+t*t/10:119+(t-26)*7;
  sky_view(ctx,t);
  country(ctx,t,distance);
  box(ctx,0,173,260,87,0,NAVY);
  for(int i=0;i<16;i++)box(ctx,i*18-distance%18,176,10,6,0,BLUE);
  box(ctx,0,173,260,3,0,AQUA);
  int approach=t<18?(18-t)*(18-t)/4:0;
  int sway=sin_lookup((t%72)*TRIG_MAX_ANGLE/72)*6/TRIG_MAX_RATIO;
  int x=224-approach+sway+exit_frame*exit_frame*4;
  if(model!=2){
    int roof=model==0?119:115;
    stroke(ctx,x-158,roof,x-169,110,NAVY);
    stroke(ctx,x-169,110,x-159,103,NAVY);
    box(ctx,x-166,103,17,2,0,NAVY);
  }
  graphics_context_set_compositing_mode(ctx,GCompOpSet);
  if(coach)graphics_draw_bitmap_in_rect(ctx,coach,GRect(x-280,109+(t%10<3),280,64));
  graphics_context_set_compositing_mode(ctx,GCompOpAssign);
  int post=320-(distance*3/2)%650;
  box(ctx,post,154,4,36,0,NAVY);
  box(ctx,post-5,145,14,20,2,WHITE);
  box(ctx,post-3,149,10,4,0,BLUE);
  box(ctx,post-3,156,10,4,0,BLUE);
  precipitation(ctx,t);
  label(ctx,30,188,200,reverse?"Reversing route":"Finding trains",BODY,WHITE);
  for(int i=0;i<3;i++){
    int n=(t+30-3*i)%30;
    int hop=n<10?n*(10-n)/4:0;
    circle(ctx,115+15*i,225-hop,hop?4:3,hop?SUN:SKY);
  }
}
