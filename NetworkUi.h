/* Foreground UNFS browser. Workspace overlays the inactive 524-byte mixer arena.
 * Protocol code lives in the shared uzenet-uzebox-client library. */
#include "unfs_client.h"
#include "uzenet_boot_client.h"
#include "uzenet_rom_identity.h"
#ifndef UZEMOD_NETWORK_BAUD
#define UZEMOD_NETWORK_BAUD 115200UL
#endif
#define NET_ROWS 6
static u8 network_loaded,network_boot_cancelled,network_image_dirty;
static u32 network_file_size;
UZENET_ROM_IDENTITY_DEFINE(uzemod_identity,"UZEMOD01",1);
typedef struct {u32 id,size;u8 kind;char label[25],author[13];} NetRow;
typedef struct {
    uf_client link;
    NetRow rows[NET_ROWS];
    char query[UF_QUERY_MAX+1];
    u32 parents[6],directory,offset,total,next;
    u8 count,selected,depth,fast;
} NetWork;
typedef char network_workspace_must_fit[(sizeof(NetWork)<=sizeof(accum_span))?1:-1];
uint8_t UzenetPlatformCancelled(void){return network_boot_cancelled;}
void UzeMODNetworkBootWaitFrame(void){
    WaitVsync(1);UpdateCursor(120);
    if((pad&BTN_B)&&!(oldpad&BTN_B))network_boot_cancelled=1;
}
static NetWork *NetworkWork(void){return (NetWork*)accum_span;}
static void NetResetESP(void){
    // Reset restores UNTool's saved baud/link; it changes no persistent setting.
    PORTD&=(u8)~_BV(PD3);DDRD|=_BV(PD3);WaitVsync(30);DDRD&=(u8)~_BV(PD3);
    UzenetBootOpenDefault();
}
static void NetPut(void *opaque,u8 byte){(void)opaque;UzenetPlatformUartPut(byte);}
static void NetPrint(u8 x,u8 y,const char *s,u8 max){while(*s&&max--)UMPrintChar(x++,y,*s++);}
static void NetMessage(const char *s){
    ClearVram();DrawWindow(0,0,31,14,PSTR("Uzenet files"),NULL,NULL);UMPrint(2,3,s);
    UMPrint(2,12,PSTR("B: cancel / back"));
}
static u8 NetRequest(u8 op,const u8 *body,u8 len){
    uf_client *c=&NetworkWork()->link;
    if(!uf_client_begin(c,op,body,len,NetPut,0))return UF_BAD_REQUEST;
    u16 start=GetVsyncCounter();
    while(c->status==UF_PENDING){
        s16 b;while((b=UzenetPlatformUartGet())>=0)uf_client_feed(c,(u8)b);
        if(c->status!=UF_PENDING)break;
        // At most one 96-byte reply is in flight; it fits during a frame wait.
        WaitVsync(1);UpdateCursor(SCREEN_TILES_V*TILE_HEIGHT);
        if((pad&BTN_B)&&!(oldpad&BTN_B)){c->status=UF_CANCELLED;break;}
        if((u16)(GetVsyncCounter()-start)>600){c->status=UF_TIMEOUT;break;}
    }
    return c->status;
}
static const char *NetError(u8 result){
    switch(result){
    case UF_DENIED:return PSTR("Directory access denied");
    case UF_NOT_FOUND:return PSTR("Directory/file not found");
    case UF_UNAVAILABLE:return PSTR("File service unavailable");
    case UF_STALE:return PSTR("Catalog changed; reconnect");
    case UF_TOO_LARGE:return PSTR("File exceeds SPI RAM");
    case UF_BAD_CRC:return PSTR("Transfer checksum error");
    case UF_TIMEOUT:return PSTR("Network timed out");
    case UF_CANCELLED:return PSTR("Cancelled");
    default:return PSTR("Network/protocol error");
    }
}
static void NetShowError(u8 error){
    NetMessage(NetError(error));UMPrint(2,10,PSTR("A/Y: return"));
    for(;;){WaitVsync(1);UpdateCursor(120);if((pad&(BTN_A|BTN_Y|BTN_B|BTN_MOUSE_LEFT))&&!(oldpad&(BTN_A|BTN_Y|BTN_B|BTN_MOUSE_LEFT)))break;}
}
static u8 NetPage(void){
    NetWork *w=NetworkWork();w->count=0;w->selected=0;w->next=w->offset;
    for(u8 row=0;row<NET_ROWS;row++){
        u8 *b=w->link.packet+UF_HEADER;
        uf_put32(b,w->directory);uf_put32(b+4,w->next);b[8]=strlen(w->query);memcpy(b+9,w->query,b[8]);
        u8 result=NetRequest(UF_LIST,b,9+b[8]);if(result)return result;
        if(w->link.length<8)return UF_BAD_REQUEST;
        b=w->link.packet+UF_HEADER;u32 next=uf_get32(b),total=uf_get32(b+4);
        w->total=total;
        if(next==w->next){if(w->next<total||w->link.length!=8)return UF_BAD_REQUEST;break;}
        if(next!=w->next+1||next>total||w->link.length<19)return UF_BAD_REQUEST;
        NetRow *r=w->rows+row;r->id=uf_get32(b+8);r->size=uf_get32(b+12);r->kind=b[16];
        u8 len=b[17];if(len>UF_LABEL_MAX||18u+len>=w->link.length||r->kind>1)return UF_BAD_REQUEST;
        u8 author=b[18+len];if(author>UF_AUTHOR_MAX||19u+len+author!=w->link.length)return UF_BAD_REQUEST;
        u8 copy=len<sizeof(r->label)-1?len:sizeof(r->label)-1;memcpy(r->label,b+18,copy);r->label[copy]=0;
        copy=author<sizeof(r->author)-1?author:sizeof(r->author)-1;memcpy(r->author,b+19+len,copy);r->author[copy]=0;
        w->count++;w->next=next;
    }
    return UF_OK;
}
static u8 NetEditSearch(void){
    static const char keys[] PROGMEM="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -:";
    char *query=NetworkWork()->query;
    u8 key=0;sprites[0].x=16;sprites[0].y=40;
    u32 saved=detected_ram-192UL;
    SpiRamWriteFrom(saved>>16,(u16)saved,query,UF_QUERY_MAX+1);
    for(;;){
        ClearVram();UMPrint(1,0,PSTR("SEARCH MUSIC"));
        NetPrint(1,2,query,30);if(strlen(query)>30)NetPrint(1,3,query+30,10);
        for(u8 i=0;i<39;i++)UMPrintChar(2+4*(i%7),5+i/7,pgm_read_byte(keys+i));
        UMPrint(1,13,PSTR("DONE     DEL    CLEAR    BACK"));
        WaitVsync(1);
        u8 oldx=sprites[0].x,oldy=sprites[0].y;UpdateCursor(120);
        u16 hit=pad&~oldpad;
        if(!((ReadJoypad(0)|ReadJoypad(1))&MOUSE_SIGNATURE)){
            sprites[0].x=oldx;sprites[0].y=oldy;
            if(hit&BTN_LEFT)key=key?key-1:38;
            if(hit&BTN_RIGHT)key=key==38?0:key+1;
            if(hit&BTN_UP)key=key>=7?key-7:key;
            if(hit&BTN_DOWN)key=key+7<39?key+7:key;
            if(hit&(BTN_LEFT|BTN_RIGHT|BTN_UP|BTN_DOWN)){
                sprites[0].x=(2+4*(key%7))*8;sprites[0].y=(5+key/7)*8;
            }
        }
        if(hit&BTN_SELECT)query[0]=0;
        if((pad&BTN_B)&&!(oldpad&BTN_B)){SpiRamReadInto(saved>>16,(u16)saved,query,UF_QUERY_MAX+1);return 0;}
        if((pad&BTN_START)&&!(oldpad&BTN_START))return 1;
        u8 len=strlen(query);
        if((pad&BTN_X)&&!(oldpad&BTN_X)){if(len)query[len-1]=0;continue;}
        if((pad&(BTN_Y|BTN_A|BTN_MOUSE_LEFT))&&!(oldpad&(BTN_Y|BTN_A|BTN_MOUSE_LEFT))){
            u8 x=sprites[0].x/8,y=sprites[0].y/8;
            if(y==13){if(x<8)return 1;else if(x<14){if(len)query[len-1]=0;}else if(x<23)query[0]=0;else{SpiRamReadInto(saved>>16,(u16)saved,query,UF_QUERY_MAX+1);return 0;}}
            else if(y>=5&&y<=10&&x>=2){u8 col=(x-2)/4,idx=(y-5)*7+col;if(col<7&&idx<39&&len<UF_QUERY_MAX){query[len]=pgm_read_byte(keys+idx);query[len+1]=0;}}
        }
    }
}
static void NetDraw(void){
    NetWork *w=NetworkWork();ClearVram();UMPrint(1,0,PSTR("NETWORK MUSIC / MOD"));
    UMPrint(1,1,PSTR("Find:"));NetPrint(7,1,w->query,24);
    UMPrint(1,2,PSTR("By:"));if(w->count&&!w->rows[w->selected].kind){if(w->rows[w->selected].author[0])NetPrint(5,2,w->rows[w->selected].author,25);else UMPrint(5,2,PSTR("UNKNOWN"));}
    for(u8 i=0;i<w->count;i++){
        UMPrintChar(1,4+i,i==w->selected?'>':' ');UMPrintChar(2,4+i,w->rows[i].kind?'/':' ');NetPrint(3,4+i,w->rows[i].label,25);
    }
    if(!w->count)UMPrint(3,5,PSTR("No matching files"));
    UMPrint(1,11,PSTR("X: search  L/R: pages"));UMPrint(1,12,PSTR("A/Y: open  B: parent/back"));
    UMPrint(1,13,PSTR("SEARCH   PREV    NEXT   BACK"));
    PrintLong(30,10,w->total);
}
static u8 NetDownload(void){
    NetWork *w=NetworkWork();u8 *b=w->link.packet+UF_HEADER;uf_put32(b,w->rows[w->selected].id);
    u8 result=NetRequest(UF_OPEN,b,4);if(result)return result;
    if(w->link.length!=10)return UF_BAD_REQUEST;
    b=w->link.packet+UF_HEADER;u16 file=uf_get16(b);u32 size=uf_get32(b+2),expected=uf_get32(b+6);
    if(!file||size<1084)return UF_BAD_REQUEST;
    if(size>detected_ram-512UL)return UF_TOO_LARGE;
    NetMessage(PSTR("Loading from Uzenet"));
    network_loaded=0;network_image_dirty=1;play_state=0;u32 crc=0xffffffffUL;
    for(u32 offset=0;offset<size;){
        b=w->link.packet+UF_HEADER;uf_put16(b,file);uf_put32(b+2,offset);u8 wanted=size-offset>UF_DATA_MAX?UF_DATA_MAX:size-offset;b[6]=wanted;
        // Explicit offsets make bounded retries safe; each retry has a new request ID.
        for(u8 attempt=0;;attempt++){
            result=NetRequest(UF_READ,b,7);
            if(result!=UF_BAD_CRC||attempt==2)break;
            b=w->link.packet+UF_HEADER;uf_put16(b,file);uf_put32(b+2,offset);b[6]=wanted;
        }
        if(result)return result;
        const u8 *data;u8 count;result=uf_client_read_result(&w->link,file,offset,wanted,&data,&count);
        if(result||count!=wanted)return result?result:UF_BAD_REQUEST;
        SpiRamWriteFrom(offset>>16,(u16)offset,(void*)data,count);
        for(u8 i=0;i<count;i++)crc=uf_crc32_byte(crc,data[i]);offset+=count;
        if(!(offset&511)){PrintLong(20,6,offset);PrintLong(20,7,size);}
    }
    if((crc^0xffffffffUL)!=expected)return UF_BAD_CRC;
    network_file_size=size;network_loaded=1;
    b=w->link.packet+UF_HEADER;uf_put16(b,file);(void)NetRequest(UF_CLOSE,b,2);
    return UF_OK;
}
static u8 NetworkBrowser(void){
    NetWork *w=NetworkWork();memset(w,0,sizeof(*w));uf_client_init(&w->link);
    network_boot_cancelled=0;network_image_dirty=0;
    NetMessage(PSTR("Connecting to Uzenet"));
    UZENET_ROM_IDENTITY_KEEP(uzemod_identity);
    NetResetESP();UzenetBootReply reply;
    for(u8 i=0;i<8;i++)w->link.packet[i]=pgm_read_byte(uzemod_identity.room_rom_id+i);
    UzenetBootResult boot=UzenetBootIdentify(w->link.packet,0,UZENET_PROBE_MODE_TCP_GAMEPLAY,1800,300,&reply);
    if(boot!=UZENET_BOOT_OK){if(boot!=UZENET_BOOT_CANCELLED)NetShowError(UF_UNAVAILABLE);return 0;}
#if UZEMOD_NETWORK_BAUD != 9600UL
    boot=UzenetBootSetCurrentBaud(UZEMOD_NETWORK_BAUD,12,90);
    if(boot!=UZENET_BOOT_OK){NetResetESP();if(boot!=UZENET_BOOT_CANCELLED)NetShowError(UF_UNAVAILABLE);return 0;}
    w->fast=1;
#endif
    u8 result=NetRequest(UF_HELLO,0,0),loaded=0;
    if(!result && (w->link.length!=3 || w->link.packet[8]<UF_PACKET_MAX ||
        w->link.packet[9]<UF_DATA_MAX || w->link.packet[10]<UF_QUERY_MAX))result=UF_UNSUPPORTED;
    if(!result){u8 *b=w->link.packet+UF_HEADER;memcpy_P(b,PSTR("/music/mod"),10);result=NetRequest(UF_MOUNT,b,10);}
    if(result)goto end;
    result=NetPage();if(result)goto end;
    for(;;){
        NetDraw();WaitVsync(1);
        u8 oldx=sprites[0].x,oldy=sprites[0].y;UpdateCursor(120);
        u16 hit=pad&~oldpad;
        if(!((ReadJoypad(0)|ReadJoypad(1))&MOUSE_SIGNATURE)){sprites[0].x=oldx;sprites[0].y=oldy;}
        if(hit&BTN_UP){if(w->selected)w->selected--;sprites[0].y=(4+w->selected)*8;}
        if(hit&BTN_DOWN){if(w->selected+1<w->count)w->selected++;sprites[0].y=(4+w->selected)*8;}
        u8 row=sprites[0].y/8;if(row>=4&&row<4+w->count)w->selected=row-4;
        u8 click=(hit&(BTN_Y|BTN_A|BTN_MOUSE_LEFT))!=0;
        u8 search=(hit&BTN_X)||(click&&ButtonHit(1,13,7,1));
        u8 prev=(hit&BTN_SL)||(click&&ButtonHit(10,13,5,1));
        u8 next=(hit&BTN_SR)||(click&&ButtonHit(17,13,5,1));
        u8 back=(hit&BTN_B)||(click&&ButtonHit(24,13,7,1));
        if(search){NetEditSearch();w->offset=0;result=NetPage();}
        else if(prev){w->offset=w->offset<NET_ROWS?0:w->offset-NET_ROWS;result=NetPage();}
        else if(next){if(w->next<w->total){w->offset=w->next;result=NetPage();}}
        else if(back){if(w->depth){w->directory=w->parents[--w->depth];w->offset=0;w->query[0]=0;result=NetPage();}else break;}
        else if(click&&w->count){
            if((hit&BTN_MOUSE_LEFT)&&(row<4||row>=4+w->count))continue;
            if(w->rows[w->selected].kind){if(w->depth>=6){result=UF_TOO_LARGE;break;}w->parents[w->depth++]=w->directory;w->directory=w->rows[w->selected].id;w->offset=0;w->query[0]=0;result=NetPage();}
            else{result=NetDownload();loaded=!result;break;}
        }
        if(result)break;
    }
end:
    if(result&&result!=UF_CANCELLED)NetShowError(result);
    if(result==UF_CANCELLED||result==UF_TIMEOUT||result==UF_BAD_CRC){
        // A broken/partial stream should not make cancellation wait on more I/O.
        NetResetESP();return 0;
    }
    network_boot_cancelled=0;
    if(w->link.mount){w->link.status=UF_OK;(void)NetRequest(UF_UNMOUNT,0,0);}
#if UZEMOD_NETWORK_BAUD != 9600UL
    if(w->fast&&UzenetBootRestoreDefaultBaud(12,90)!=UZENET_BOOT_OK)NetResetESP();
#endif
    return loaded;
}
