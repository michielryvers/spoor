#include <pebble.h>
#include "digits.h"

#define BLUE GColorFromHEX(0x0055AA)
#define NAVY GColorFromHEX(0x000055)
#define SUN GColorFromHEX(0xFFFF55)
#define RED GColorFromHEX(0xAA0000)
#define WHITE GColorWhite
#define AQUA GColorFromHEX(0xAAFFFF)
#define SMALL FONT_KEY_GOTHIC_14_BOLD
#define BODY FONT_KEY_GOTHIC_18_BOLD
#define TITLE FONT_KEY_GOTHIC_24_BOLD
#define LARGE FONT_KEY_GOTHIC_28_BOLD

enum { READY, SETUP, ERROR, EMPTY, STALE, WAITING };
enum { STILL, ENTER, SCROLL, FLIP, CHANGE, FLAP, DEPART, RIDE, ARRIVE };
static int ride_frame;
static bool alerts;
static char old_time[7];
static int32_t warned;
typedef struct {
  int32_t dep;
  char time[7], scheduled[7], arrival[7], train[18], platform[9];
  int delay, changes, duration;
  bool changed, cancelled;
  char headsign[64], via[64], next[48];
} Train;

static Train trains[5];
static int count, index_now, previous, status=WAITING, motion, frame, direction, age;
static char from[64], to[64], rows[1600];
static bool detail, reverse;
static Window *window;
static Layer *layer;
static AppTimer *anim, *timeout;
static int32_t stamp;
static int xoff, yoff;

static void box(GContext *ctx,int x,int y,int w,int h,int radius,GColor col) {
  graphics_context_set_fill_color(ctx,col);
  graphics_fill_rect(ctx,GRect(x+xoff,y+yoff,w,h),radius,GCornersAll);
}
static void label(GContext *ctx,int x,int y,int w,const char *s,const char *key,GColor col) {
  graphics_context_set_text_color(ctx,col);
  graphics_draw_text(ctx,s,fonts_get_system_font(key),GRect(x+xoff,y+yoff,w,60),
    GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);
}
static void title(GContext *ctx,int y,const char *s,GColor color) {
  size_t len=strlen(s);
  label(ctx,22,y+(len>18?5:len>14?2:0),216,s,len>18?BODY:len>14?TITLE:LARGE,color);
}
static void circle(GContext *ctx,int x,int y,int r,GColor col) {
  graphics_context_set_fill_color(ctx,col);
  graphics_fill_circle(ctx,GPoint(x+xoff,y+yoff),r);
}
static void train_icon(GContext *ctx,int x,int y,int scale) {
  int s=scale;
  box(ctx,x-8*s,y-9*s,16*s,16*s,4*s,WHITE);
  box(ctx,x-6*s,y-6*s,12*s,6*s,s,BLUE);
  for(int i=-1;i<=1;i+=2) {
    circle(ctx,x+i*4*s,y+3*s,s,BLUE);
    box(ctx,x+i*5*s-s,y+7*s,3*s,2*s,0,WHITE);
  }
}
#include "ride.h"

static void step(void *unused) {
  anim=NULL;
  if(motion==RIDE) {
    ride_frame++;
    anim=app_timer_register(40,step,NULL);
  } else if (++frame>=10) {motion=STILL;clear_scene();}
  else anim=app_timer_register(25,step,NULL);
  layer_mark_dirty(layer);
}
static void animate(int kind,int dir) {
  if(anim) app_timer_cancel(anim);
  motion=kind;frame=0;direction=dir;
  if(kind==RIDE){ride_frame=0;next_scene();}
  anim=app_timer_register(kind==RIDE?40:25,step,NULL);
  layer_mark_dirty(layer);
}
static void train_track(GContext *ctx,int y) {
  int pos=motion==STILL?174:frame*174/10;
  box(ctx,43,y,174,2,0,AQUA);
  box(ctx,43,y,pos,2,0,SUN);
  circle(ctx,43,y,3,WHITE);
  circle(ctx,43+pos,y,4,SUN);
}
static void clock_digits(GContext *ctx,int y,Train *t) {
  const int left[]={25,48,65,82,105};
  for(int i=0;i<5;i++){
    bool flip=motion==FLAP && old_time[i]!=t->time[i];
    char ch=flip && frame<5?old_time[i]:t->time[i];
    int scale=flip?(frame<5?5-frame:frame-5):5;
    if(!scale)continue;
    for(int row=0;row<32;row++){
      if(flip && (row==16 || (row<16?16-row:row-16)*5>=16*scale))continue;
      uint32_t bits=digits[ch>='0'&&ch<='9'?ch-'0':10][16+(row-16)*5/scale];
      for(int x=0;bits;){
        if(!(bits&1)){bits>>=1;x++;continue;}
        int start=x;
        while(bits&1){bits>>=1;x++;}
        box(ctx,left[i]+start+11,y+row,x-start,1,0,t->cancelled?RED:NAVY);
      }
    }
  }
}
static void compact(GContext *ctx,Train *t,int y) {
  char s[28];
  label(ctx,36,y,64,t->time,TITLE,WHITE);
  if(t->cancelled) {
    label(ctx,106,y+4,112,"Cancelled",BODY,SUN);
    box(ctx,45,y+16,46,2,0,SUN);
    return;
  }
  if(t->delay)snprintf(s,sizeof s,"%+dm",t->delay);
  else {
    snprintf(s,sizeof s,"%s",t->arrival);
    box(ctx,98,y+16,10,2,0,AQUA);
    for(int k=0;k<4;k++)box(ctx,104+k,y+13+k,2,8-2*k,0,AQUA);
  }
  label(ctx,109,y+4,54,s,BODY,t->delay?SUN:AQUA);
  snprintf(s,sizeof s,"P%s",t->platform);
  box(ctx,166,y+6,44,21,5,t->changed?SUN:NAVY);
  label(ctx,166,y+3,44,s,BODY,t->changed?NAVY:WHITE);
}
static void board(GContext *ctx,Train *t) {
  char s[72];
  int mins=(t->dep-time(NULL)+59)/60;
  bool stale=status==STALE || age>=120;
  if(stale) strcpy(s,"OFFLINE");
  else if(t->cancelled) strcpy(s,"CANCELLED");
  else if(mins>60) snprintf(s,sizeof s,"%dh %02dm",mins/60,mins%60);
  else if(mins>0) snprintf(s,sizeof s,"IN %d MIN",mins);
  else strcpy(s,"DUE");
  bool urgent=!stale&&!t->cancelled&&mins<=5;
  if(urgent)box(ctx,78,10,104,26,12,SUN);
  if(motion==DEPART){
    box(ctx,65,31,130,2,0,AQUA);
    train_icon(ctx,65+frame*frame*2,21,1);
  } else {
    if(urgent)box(ctx,81,12,22,22,10,BLUE);
    train_icon(ctx,urgent?92:88,23,1);
    label(ctx,96,urgent?6:10,88,s,urgent?TITLE:BODY,urgent?NAVY:SUN);
  }
  title(ctx,31,to,WHITE);
  int first=index_now>2?index_now-2:0;
  int slot=index_now-first;
  int top=64+(count<3?(3-count)*12:0);
  int y=top+slot*32;
  if(motion==SCROLL && previous>=first && previous<first+3)
    y+=(previous-index_now)*32*(10-frame)*(10-frame)/100;
  for(int i=first;i<count && i<first+3;i++){
    if(i!=index_now)compact(ctx,&trains[i],top+(i-first)*32+(i>index_now?76:0));
  }
  yoff+=y-82;
  box(ctx,0,82,260,77,0,WHITE);
  // Ticket stub: keep the platform visually separate even when it changes.
  circle(ctx,148,82,4,BLUE);
  circle(ctx,148,159,4,NAVY);
  for(int k=90;k<153;k+=7)box(ctx,148,k,1,3,0,GColorLightGray);
  int bounce=(motion==CHANGE || (t->changed && (motion==ENTER||motion==SCROLL))) && frame<8 ? (frame<4?-frame*2:(frame-8)*2):0;
  GColor sign=t->cancelled?RED:t->changed?SUN:BLUE;
  GColor ink=t->changed&&!t->cancelled?NAVY:WHITE;
  box(ctx,157,89+bounce,66,62,9,sign);
  label(ctx,157,89+bounce,66,t->changed&&!t->cancelled?"NEW PLAT":"PLAT",SMALL,ink);
  bool numeric=!t->cancelled;
  for(const char *p=t->platform;*p;p++) if(*p<'0'||*p>'9') numeric=false;
  label(ctx,157,102+bounce,66,t->cancelled?"--":t->platform,
    !numeric || strlen(t->platform)>2?TITLE:FONT_KEY_BITHAM_34_MEDIUM_NUMBERS,ink);
  clock_digits(ctx,92,t);
  if(t->cancelled) {
    box(ctx,36,109,104,3,0,RED);strcpy(s,"Cancelled");
  } else if(t->delay) snprintf(s,sizeof s,"%s   %+d min",t->scheduled,t->delay);
  else if(t->changes)snprintf(s,sizeof s,"%d change%s",t->changes,t->changes==1?"":"s");
  else strcpy(s,"On time · Direct");
  label(ctx,23,125,130,s,BODY,t->delay||t->cancelled?RED:BLUE);
  if(t->cancelled) strcpy(s,"See next train");
  else if(t->changes && t->delay)snprintf(s,sizeof s,"Arrive %s · %d change%s",t->arrival,t->changes,t->changes==1?"":"s");
  else snprintf(s,sizeof s,"Arrive %s  ·  %s",t->arrival,t->train);
  box(ctx,0,159,260,31,0,NAVY);
  label(ctx,30,162,200,s,BODY,WHITE);
  yoff-=y-82;
}
static void journey_line(GContext *ctx,Train *t){
  box(ctx,32,101,196,2,0,AQUA);
  for(int i=0;i<2;i++){
    circle(ctx,32+i*196,102,5,WHITE);
    circle(ctx,32+i*196,102,2,BLUE);
  }
  if(t->cancelled)return;
  // A single short arrival, not a live train-position indicator.
  int remain=motion==FLIP && detail ? 10-frame:0;
  int x=99-68*remain*remain/100;
  for(int car=0;car<2;car++){
    int a=x+car*31;
    box(ctx,a,86,30,13,3,WHITE);
    box(ctx,a+3,88,24,5,1,NAVY);
    for(int i=0;i<3;i++)box(ctx,a+8+i*6,88,1,5,0,WHITE);
    box(ctx,a+2,95,26,2,0,BLUE);
    box(ctx,a+(car?2:23),87,4,11,0,GColorRed);
    circle(ctx,a+6,99,2,NAVY);circle(ctx,a+24,99,2,NAVY);
  }
  box(ctx,x+57,91,6,7,2,SUN);
  box(ctx,x+30,91,1,6,0,NAVY);
}
static void journey(GContext *ctx,Train *t) {
  char s[84];
  if(status==STALE||age>=120)strcpy(s,"OFFLINE");
  else if(t->cancelled || !t->duration)snprintf(s,sizeof s,"%s",t->train);
  else if(t->duration>=60)snprintf(s,sizeof s,"%s · %dh%02d",t->train,t->duration/60,t->duration%60);
  else snprintf(s,sizeof s,"%s · %d min",t->train,t->duration);
  label(ctx,0,13,260,s,BODY,SUN);
  title(ctx,31,from,WHITE);
  snprintf(s,sizeof s,"%s   ·   %s %s",t->time,t->changed?"New plat":"Plat",t->platform);
  label(ctx,12,59,236,t->cancelled?"Cancelled":s,BODY,t->changed?SUN:WHITE);
  journey_line(ctx,t);
  box(ctx,0,111,260,56,0,WHITE);
  if(t->cancelled){
    label(ctx,0,115,260,"Cancelled",TITLE,RED);
    label(ctx,0,141,260,"Up / Down for alternatives",BODY,NAVY);
  } else if(t->changes) {
    snprintf(s,sizeof s,"%s at %s",t->changes>1?"First change":"Change",t->via);
    label(ctx,7,113,246,s,BODY,NAVY);
    label(ctx,5,137,250,t->next,BODY,BLUE);
  } else {
    label(ctx,0,112,260,"TRAIN TOWARDS",SMALL,BLUE);
    title(ctx,127,t->headsign,NAVY);
  }
  title(ctx,167,to,WHITE);
  snprintf(s,sizeof s,"Arrive %s",t->arrival);
  label(ctx,20,199,220,t->cancelled?t->train:s,BODY,SUN);
  label(ctx,50,224,160,"Hold to reverse",SMALL,AQUA);
}
static void draw(Layer *l,GContext *ctx) {
  xoff=yoff=0;
  box(ctx,0,0,260,260,0,BLUE);
  if(motion==RIDE || motion==ARRIVE){
    landscape(ctx,ride_frame+frame,motion==ARRIVE?frame:0);
    if(motion==RIDE)return;
    // The departure board follows the train like a trailing carriage.
    xoff=-260+(frame*frame*(30-2*frame)*260)/1000;
    box(ctx,0,0,260,260,0,BLUE);
    box(ctx,257,0,3,260,0,SUN);
  }
  int remain=10-frame;
  int slide=direction*remain*remain*remain*260/1000;
  if(motion==SCROLL && detail && previous<count) {
    yoff=slide-direction*260;
    journey(ctx,&trains[previous]);
    yoff=slide;
  }
  if(motion==FLIP && count) {
    xoff=slide-direction*260;
    if(detail)board(ctx,&trains[index_now]);
    else journey(ctx,&trains[index_now]);
  }
  if(motion==FLIP) xoff=slide;
  if(motion==ENTER)yoff=remain*remain/3;
  if(count) {
    if(detail) journey(ctx,&trains[index_now]);
    else board(ctx,&trains[index_now]);
  } else {
    train_icon(ctx,130,65,2);
    const char *heading=status==SETUP?"Set your route":status==ERROR?"No connection":
      status==EMPTY?"No departures":"Spoor";
    title(ctx,90,heading,WHITE);
    train_track(ctx,141);
    label(ctx,20,155,220,status==SETUP?"Open Spoor settings":status==WAITING?"Finding trains…":
      status==EMPTY?"Try the return route":"Select to retry",BODY,WHITE);
    label(ctx,28,181,204,status==SETUP?"in the Pebble app":status==EMPTY?"Hold Select":"",BODY,AQUA);
  }
}
static void failed(void *unused) {
  timeout=NULL;
  status=count?STALE:ERROR;
  if(!count)animate(ENTER,1);
  else layer_mark_dirty(layer);
}
static void wait_for_reply(void) {
  if(timeout)app_timer_cancel(timeout);
  timeout=app_timer_register(16000,failed,NULL);
}
static void refresh(void) {
  DictionaryIterator *it;
  if(app_message_outbox_begin(&it)==APP_MSG_OK) {
    dict_write_uint8(it,MESSAGE_KEY_Reverse,reverse);
    app_message_outbox_send();
  }
  wait_for_reply();
}
static void select_click(ClickRecognizerRef ref,void *context) {
  if(!count) {
    if(status!=WAITING){status=WAITING;refresh();animate(RIDE,1);}
    return;
  }
  detail=!detail;animate(FLIP,detail?1:-1);
}
static void swap(ClickRecognizerRef ref,void *context) {
  if(status==SETUP)return;
  reverse=!reverse;detail=false;count=0;index_now=0;status=WAITING;
  refresh();animate(RIDE,1);
}
static void browse(ClickRecognizerRef ref,void *context) {
  if(count<2)return;
  int dir=click_recognizer_get_button_id(ref)==BUTTON_ID_DOWN?1:-1;
  previous=index_now;
  index_now=(index_now+dir+count)%count;
  animate(SCROLL,dir);
}
static void back_click(ClickRecognizerRef ref,void *context){
  if(detail && count){detail=false;animate(FLIP,-1);}
  else window_stack_pop(true);
}
static void clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_BACK,back_click);
  window_single_click_subscribe(BUTTON_ID_UP,browse);
  window_single_click_subscribe(BUTTON_ID_DOWN,browse);
  window_single_click_subscribe(BUTTON_ID_SELECT,select_click);
  window_long_click_subscribe(BUTTON_ID_SELECT,550,swap,NULL);
}
static bool unpack(char *row,Train *t) {
  char *f[13];
  for(int i=0;i<13;i++) {
    if(!row)return false;
    f[i]=row;
    row=strchr(row,'|');
    if(row)*row++=0;
  }
  t->dep=atoi(f[0]);t->delay=atoi(f[4]);t->changed=atoi(f[7]);t->cancelled=atoi(f[8]);t->changes=atoi(f[10]);
  t->duration=row?atoi(row):0;
  snprintf(t->time,sizeof t->time,"%s",f[1]);
  snprintf(t->scheduled,sizeof t->scheduled,"%s",f[2]);
  snprintf(t->arrival,sizeof t->arrival,"%s",f[3]);
  snprintf(t->train,sizeof t->train,"%s",f[5]);
  snprintf(t->platform,sizeof t->platform,"%s",f[6]);
  snprintf(t->headsign,sizeof t->headsign,"%s",f[9]);
  snprintf(t->via,sizeof t->via,"%s",f[11]);
  snprintf(t->next,sizeof t->next,"%s",f[12]);
  return true;
}
static void receive(DictionaryIterator *it,void *context) {
  Tuple *condition=dict_find(it,MESSAGE_KEY_Weather);
  if(condition){
    Tuple *rise=dict_find(it,MESSAGE_KEY_Sunrise),*set=dict_find(it,MESSAGE_KEY_Sunset);
    if(rise && set)update_sky(condition->value->uint8,rise->value->int32,set->value->int32);
    return;
  }
  Tuple *state=dict_find(it,MESSAGE_KEY_Status);
  if(!state)return;
  if(timeout){app_timer_cancel(timeout);timeout=NULL;}
  int old_count=count;
  Tuple *opt=dict_find(it,MESSAGE_KEY_Alerts);
  if(opt)alerts=opt->value->uint8;
  Train old=trains[index_now];
  bool keep=index_now>0 || detail;
  status=state->value->uint8;count=index_now=0;
  Tuple *src=dict_find(it,MESSAGE_KEY_From),*dst=dict_find(it,MESSAGE_KEY_To);
  Tuple *list=dict_find(it,MESSAGE_KEY_Rows),*when=dict_find(it,MESSAGE_KEY_Stamp);
  if(src&&dst&&list&&when) {
    if(strcmp(to,dst->value->cstring)||strcmp(from,src->value->cstring)) {detail=false;keep=false;}
    snprintf(from,sizeof from,"%s",src->value->cstring);
    snprintf(to,sizeof to,"%s",dst->value->cstring);
    stamp=when->value->int32;age=time(NULL)-stamp;
    snprintf(rows,sizeof rows,"%s",list->value->cstring);
    char *p=rows;
    while(p && *p && count<5) {
      char *next=strchr(p,'~');
      if(next)*next++=0;
      if(unpack(p,&trains[count])) {
        if(keep&&!strcmp(old.train,trains[count].train) && !strcmp(old.scheduled,trains[count].scheduled)){
          index_now=count;keep=false;
        }
        count++;
      }
      p=next;
    }
  }
  if(keep || !count)detail=false;
  if(!old_count) animate(count && motion==RIDE?ARRIVE:ENTER,1);
  else if(count && !strcmp(old.train,trains[index_now].train) && strcmp(old.platform,trains[index_now].platform)){
    if(alerts && status==READY && !trains[index_now].cancelled)vibes_double_pulse();
    animate(CHANGE,1);
  }
  else if(count && !detail && !strcmp(old.train,trains[index_now].train) && strcmp(old.time,trains[index_now].time)){
    strcpy(old_time,old.time);animate(FLAP,1);
  }
  else layer_mark_dirty(layer);
}
static void tick(struct tm *tm,TimeUnits units) {
  time_t now=time(NULL);
  age=now-stamp;
  while(count && trains[0].dep<=now) {
    count--;
    memmove(trains,trains+1,sizeof(Train)*count);
    if(index_now)index_now--;
    else {detail=false;animate(DEPART,1);}
    if(!count){status=WAITING;animate(RIDE,1);}
  }
  Train *t=&trains[index_now];
  if(count && alerts && status==READY && age<120 && !t->cancelled &&
     t->dep-now<=300 && t->dep-now>240 && warned!=t->dep){
    warned=t->dep;vibes_short_pulse();
  }
  if(status!=SETUP && !timeout) refresh();
  layer_mark_dirty(layer);
}
int main(void) {
  window=window_create();
  window_set_background_color(window,BLUE);
  window_set_click_config_provider(window,clicks);
  Layer *root=window_get_root_layer(window);
  layer=layer_create(layer_get_bounds(root));
  layer_set_update_proc(layer,draw);layer_add_child(root,layer);
  app_message_register_inbox_received(receive);
  app_message_open(2048,64);
  window_stack_push(window,true);animate(RIDE,1);wait_for_reply();
  tick_timer_service_subscribe(MINUTE_UNIT,tick);
  app_event_loop();
  tick_timer_service_unsubscribe();
  if(anim)app_timer_cancel(anim);
  if(timeout)app_timer_cancel(timeout);
  clear_scene();
  layer_destroy(layer);window_destroy(window);
}
