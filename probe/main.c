/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stddef.h>
void *memset(void *,int,size_t);
void *memcpy(void *,const void *,size_t);
int memcmp(const void *,const void *,size_t);
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_usb.h"
#include "fm1_lcd_hw.h"
#include "lcd.c"
#include "reader.h"
#if defined(ML_USB_APP_START) && !defined(ML_FWSC_BROWSER)
#error "USB app start requires native browser"
#endif
#ifdef ML_FWSC_BROWSER
#include "browser.h"
#ifdef ML_USB_AUTO_BACKUP
#include "session.h"
#endif
#ifndef ML_STANDARD_INSTALL
#error "FWSC browser must use the standard installer"
#endif
#endif
#if defined(ML_USB_AUTO_BACKUP) && (!defined(ML_FWSC_BROWSER) || !defined(ML_USB_APP_START) || !defined(PHASE4_FULL_TEST) || !defined(ML_DEVICE_WRITE))
#error "P9B automatic backup requires the standard USB installer"
#endif
#if defined(ML_USB_BACKUP_TEST)
#include "device_read.h"
#include "backup.h"
#if defined(ML_DEVICE_WRITE) || defined(PHASE4_INSTALL)
#error "P9 backup-only test must not link NOR write support"
#endif
#elif defined(PHASE2_RAM)
#ifdef ML_USB_APP_CHAIN
#include "app_chain.h"
#ifdef ML_USB_AUTO_CHAIN
#include "p9b_app_expected.h"
#else
#include "app_expected.h"
#endif
#include "sha256.h"
#else
#include "phase2_fixture_expected.h"
#endif
extern uint32_t ml_usb_stage2(void);
#elif defined(PHASE3_RAM)
#include "fwsc.h"
#ifdef PHASE3_DEVICE
#include "device_read.h"
#ifdef PHASE4_INSTALL
#include "install.h"
#if defined(ML_STANDARD_INSTALL) && (!defined(PHASE4_FULL_TEST) || defined(PHASE4_ONE_SECTOR) || defined(ML_MASHINA_TRANSITION) || defined(ML_SUM1_TRANSITION))
#error "Standard installer requires independent full-install harness"
#endif
#ifdef ML_SUM1_TRANSITION
#include "sum1_release.h"
#if !defined(PHASE4_FULL_TEST) || defined(PHASE4_ONE_SECTOR)
#error "P6b requires the full-install harness"
#endif
#endif
#if defined(ML_MASHINA_TRANSITION) && (!defined(PHASE4_FULL_TEST) || defined(PHASE4_ONE_SECTOR))
#error P5a requires the full-install harness and never the probe writer
#endif
#if defined(PHASE4_FULL_TEST) && (defined(PHASE4_PREFLIGHT_ONLY) || defined(PHASE4_ONE_SECTOR) || !defined(ML_DEVICE_WRITE))
#error "P4d must be the explicitly write-enabled full app test"
#endif
#if defined(PHASE4_PREFLIGHT_ONLY) && defined(ML_DEVICE_WRITE)
#error "Preflight cannot link write support"
#endif
#endif
#endif
#else
#include "fixture_expected.h"
#endif

/* A deliberately tiny screen font, rows packed as five bits. */
static const uint8_t font[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},{0,0,0,31,0,0,0},{0,4,4,0,4,4,0},
 {0,0,0,0,0,6,6},{1,2,2,4,8,8,16},{0,0,0,0,0,0,0},
 {14,17,1,2,4,0,4},{0,0,0,0,0,0,31},{0,4,4,31,4,4,0},
 {0,0,9,22,0,0,0},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8},
 {14,8,8,8,8,8,14},{14,2,2,2,2,2,14},{4,4,4,4,4,0,4},
 {4,4,8,0,0,0,0},{12,18,20,8,21,18,13},{0,0,0,0,0,4,8},
 {0,0,31,0,31,0,0},{10,10,31,10,31,10,10},{14,17,23,21,23,16,14},
 {17,2,4,8,16,17,0},{4,15,20,14,5,30,4}
};
static unsigned glyph(char c){if(c>='A'&&c<='Z')return (unsigned)(c-'A');if(c>='0'&&c<='9')return 26u+(unsigned)(c-'0');switch(c){case '-':return 36;case ':':return 37;case '.':return 38;case '/':return 39;case ' ':return 40;case '?':return 41;case '_':return 42;case '+':return 43;case '~':return 44;case '(':return 45;case ')':return 46;case '[':return 47;case ']':return 48;case '!':return 49;case '\'':return 50;case '&':return 51;case ',':return 52;case '=':return 53;case '#':return 54;case '@':return 55;case '%':return 56;case 36:return 57;default:return 41;}}
static uint16_t rowpixels[240*16] __attribute__((aligned(4)));
static void textline_bg(unsigned y,const char *s,uint16_t color,uint16_t bg,unsigned scale){
    unsigned h=8u*scale;uint16_t swap=(uint16_t)((color>>8)|(color<<8));
    lcd_sync();uint16_t bgswap=(uint16_t)((bg>>8)|(bg<<8));
    if(!bg)memset(rowpixels,0,240u*h*2);
    else for(unsigned i=0;i<240u*h;i++)rowpixels[i]=bgswap;
    for(unsigned j=0;s[j]&&j<240u/(6u*scale);j++){
        const uint8_t *g=font[glyph(s[j])];
        for(unsigned r=0;r<7;r++)for(unsigned x=0;x<5;x++)if(g[r]&(16u>>x))
            for(unsigned dy=0;dy<scale;dy++)for(unsigned dx=0;dx<scale;dx++)
                rowpixels[(r*scale+dy)*240+j*6*scale+x*scale+dx]=swap;
    }
    lcd_blit(0,y,240,h,rowpixels);lcd_sync();
}
static void textline(unsigned y,const char *s,uint16_t color,unsigned scale){textline_bg(y,s,color,0,scale);}
static void probe_status(const char *s){textline(112,s,0xffff,1);}
__attribute__((noreturn)) static void result(const char *s,const char *why,int ok){
    fm1_usb_host_off();
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(72,s,ok?0x07e0:0xf800,2);
    textline(104,why,0xffff,1);
    textline(174,"POWER OFF / ON TO EXIT",0xffff,1);
    for(;;){fm1_wdt_feed();fm1_delay_ms(100);}
}
#ifndef PHASE2_RAM
/* SIE register subset from the Felucca USB driver. Each access is bounded. */
enum {S_FADDR=0,S_POWER=1,S_INDEX=14,S_TXMAXP=16,S_CSR0=17,S_TXCSR1=17,S_RXMAXP=19,S_RXCSR1=20,S_COUNT0=22,S_RXCOUNT1=22};
static int sie_fault;
static void sie_wr(uint32_t r,uint32_t v){
    if(!fm1_usb_sie_on()){sie_fault=1;return;}
    fm1_usb_sie_wr_start(r,v);uint32_t n=20000;
    while(!fm1_usb_sie_done()&&--n){}if(!n)sie_fault=1;
}
static uint32_t sie_rd(uint32_t r){
    if(!fm1_usb_sie_on()){sie_fault=1;return 0;}
    fm1_usb_sie_rd_start(r);uint32_t n=20000;
    while(!fm1_usb_sie_done()&&--n){}if(!n){sie_fault=1;return 0;}
    return fm1_usb_sie_data();
}
#include "usb_storage_host.h"
static int read_sector(void *ctx,uint32_t lba){(void)ctx;int r=us_read(lba);return r||sie_fault;}
#if defined(ML_USB_BACKUP_TEST) || defined(ML_USB_AUTO_BACKUP)
static int backup_write_sector(void *ctx,uint32_t lba){(void)ctx;return us_write(lba)||sie_fault;}
static int backup_flush(void *ctx){(void)ctx;return us_flush()||sie_fault;}
static void backup_progress(unsigned stage,uint32_t at){
    static const char *labels[]={"SAVING RAW FLASH TO USB","VERIFYING RAW BACKUP","PUBLISHING BACKUP FILE","REOPENING AND VERIFYING"};
    fm1_wdt_feed();
    if(at%32768u)return;
    textline(114,labels[stage],0xffff,1);
    unsigned pct=at/(ML_RAW_BACKUP_BYTES/100u);if(pct>100)pct=100;
    char line[]="PROGRESS:   000%";
    line[12]=(char)('0'+pct/100u);line[13]=(char)('0'+pct/10u%10u);line[14]=(char)('0'+pct%10u);
    textline(128,line,0xffff,1);
}
__attribute__((noreturn)) static void backup_error(ml_backup_rc rc){
    static const char *errors[]={"USB TRANSPORT ERROR","NO SPACE / DIRECTORY / USB ERROR","NOR READ FAILED","USB WRITE OR FLUSH FAILED","BACKUP DATA VERIFY FAILED","PUBLISH FAILED - CHECK USB","FILE READBACK FAILED"};
#ifdef ML_USB_AUTO_BACKUP
    ml_device_disarm();
#endif
    ml_device_close();fm1_usb_host_off();
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"USB BACKUP FAILED",0xf800,2);
    textline(92,errors[rc],0xffff,1);
    textline(114,"NO FM1 FLASH WRITES",0x07e0,1);
    textline(138,"CHECK USB STICK ON PC",0xfd20,1);
    textline(170,"POWER OFF / ON TO EXIT",0xffff,1);
    for(;;){fm1_wdt_feed();fm1_delay_ms(100);}
}
#endif
#ifdef ML_USB_AUTO_BACKUP
static ml_backup_session backup_session;
static void backup_path_line(char line[32]){
    const char path[]="LOADER/BACK0000.BIN";
    memcpy(line,path,sizeof path);
    memcpy(line+7,backup_session.name,8);
}
#endif
#ifdef ML_USB_BACKUP_TEST
__attribute__((noreturn)) static void backup_test(void){
    ml_device_hw hw;
    probe_status("CHECKING DEVICE FLASH");
    if(ml_device_open(&hw)||!ml_device_supported_read(hw.jedec,hw.capacity)){
        ml_device_close();result("DEVICE REJECTED","UNSUPPORTED NOR OR EFUSE",0);
    }
    probe_status("USB HOST START");
    int mounted=0;
    for(unsigned i=0;i<3;i++){sie_fault=0;if(!us_mount()&&!sie_fault){mounted=1;break;}fm1_usb_host_off();us_wait_ms(300);}
    if(!mounted){ml_device_close();result("USB ERROR",sie_fault?"SIE ACCESS FAILED":us_err,0);}
    sqfat_t fat={.blocks=us_blocks,.sec=us_sec,.read=read_sector,.write=backup_write_sector,.flush=backup_flush};
    uint32_t folder=0,size=0;
    if(sf_mount(&fat)||probe_find(&fat,fat.root,"LOADER     ",1,&folder,&size)||sie_fault){
        ml_device_close();result("USB BACKUP FAILED","NEED FAT32 AND /LOADER FOLDER",0);
    }
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"CREATING BACKUP",0xfd20,2);
    textline(88,"NO FM1 FLASH WRITES",0x07e0,1);
    textline(150,"DO NOT UNPLUG OR POWER OFF",0xfd20,1);
    char name[9];
    ml_backup_rc rc=ml_backup_create(&fat,folder,ml_device_read,0,backup_progress,name);
    ml_device_close();
    if(rc!=ML_BAK_OK||sie_fault)backup_error(rc);
    fm1_usb_host_off();lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"USB BACKUP OK",0x07e0,2);
    char path[]="LOADER/BACK0000.BIN";memcpy(path+7,name,8);
    textline(92,path,0xffff,1);
    textline(108,"1048576 BYTES SAVED",0xffff,1);
    textline(124,"FULL BYTE READBACK OK",0x07e0,1);
    textline(140,"NO FM1 FLASH WRITES",0x07e0,1);
    textline(170,"REMOVE USB - POWER OFF / ON",0xffff,1);
    for(;;){fm1_wdt_feed();fm1_delay_ms(100);}
}
#endif
#ifdef PHASE3_RAM
/* Adapt the tested FAT32 forward-only file reader to the portable inspector.
 * Skipped bytes are actually read; don't bypass chain traversal or bounds. */
static fwsc_work inspect_work;
static fwsc_info inspect_info;
#ifdef PHASE3_DEEP
static fwsc_app_info inspect_app;
#ifdef PHASE3_DEVICE
static ml_device_hw inspect_hw;
static fwsc_device_info inspect_device;
#ifdef PHASE4_PLAN
#ifdef ML_STANDARD_INSTALL
static ml_standard_plan inspect_plan;
#else
static fwsc_plan inspect_plan;
#endif
#ifdef PHASE4_INSTALL
static ml_install install_state;
#endif
#endif
#endif
#endif
static uint8_t inspect_skip[512];
static int inspect_read_at(void *ctx,uint32_t at,uint8_t *out,uint32_t n){
    sqfat_file_t *v=ctx;
    if(at>v->size||n>v->size-at)return -1;
    if(at<v->pos&&sf_file(v,0,inspect_skip,0))return -1;
    while(v->pos<at){
        uint32_t z=at-v->pos;if(z>sizeof inspect_skip)z=sizeof inspect_skip;
        if(sf_file(v,v->pos,inspect_skip,z))return -1;
    }
    return sf_file(v,at,out,n)||sie_fault;
}
static void decimal_line(char out[40],const char *label,uint32_t value){
    unsigned i=0,j=0;char tmp[10];
    while(label[i]&&i<28){out[i]=label[i];i++;}
    do{tmp[j++]=(char)('0'+value%10u);value/=10u;}while(value&&j<sizeof tmp);
    while(j)out[i++]=tmp[--j];out[i]=0;
}
__attribute__((noreturn)) static void inspect_success(void){
    fm1_usb_host_off();lcd_fill(0,64,240,176,0);lcd_sync();
#ifdef PHASE4_ONE_SECTOR
    textline(66,"SECTOR TEST OK",0x07e0,2);
    char line[40];decimal_line(line,"VERIFIED SECTORS: ",install_state.verified);textline(104,line,0xffff,1);
    textline(92,"ERASE + RESTORE OK",0x07e0,1);
    textline(120,"ORIGINAL FLASH MATCH",0x07e0,1);
    textline(152,"NO APP OR BOOT WRITES",0xffff,1);
    textline(184,"POWER OFF / ON TO EXIT",0xffff,1);
#elif defined(PHASE4_PREFLIGHT_ONLY)
    textline(66,"BACKUP MATCH OK",0x07e0,2);
    char line[40];
    decimal_line(line,"APP TO WRITE: ",install_state.changed);textline(92,line,0xffff,1);
    decimal_line(line,"RESET TO ERASE: ",install_state.reset_nonblank);textline(104,line,0xffff,1);
    textline(120,"FULL BACKUP BYTE MATCH",0x07e0,1);
    textline(140,"USB AND FLASH READ OK",0x07e0,1);
    textline(152,"RECOVERY CHECK PENDING",0xfd20,1);
    textline(164,"NO FLASH WRITES",0xfd20,1);
    textline(184,"POWER OFF / ON TO EXIT",0xffff,1);
#elif defined(PHASE4_INSTALL)
    textline(66,"INSTALL OK",0x07e0,2);
    char line[40];
#ifdef ML_STANDARD_INSTALL
    decimal_line(line,"PACKAGE WRITTEN: ",install_state.app_written);textline(92,line,0xffff,1);
    textline(104,"NO EXTRA ERASES",0xffff,1);
#else
    decimal_line(line,"APP WRITTEN: ",install_state.app_written);textline(92,line,0xffff,1);
    decimal_line(line,"RESET ERASED: ",install_state.reset_written);textline(104,line,0xffff,1);
#endif
    decimal_line(line,"VERIFIED SECTORS: ",install_state.verified);textline(116,line,0xffff,1);
    textline(140,"BOOT AND RESERVE UNCHANGED",0x07e0,1);
    textline(152,"FULL BYTE READBACK OK",0x07e0,1);
#ifdef ML_USB_AUTO_BACKUP
    char path[32];backup_path_line(path);textline(166,path,0x07e0,1);
#endif
    textline(184,"REMOVE USB - POWER OFF / ON",0xffff,1);
#elif defined(PHASE4_PLAN)
    textline(66,"DRY RUN OK",0x07e0,2);
    char planline[40];
    decimal_line(planline,"APP SECTORS: ",FWSC_PLAN_COUNT);textline(92,planline,0xffff,1);
    decimal_line(planline,"CHANGE: ",inspect_plan.changed);textline(104,planline,0xffff,1);
    decimal_line(planline,"UNCHANGED: ",inspect_plan.matching);textline(116,planline,0xffff,1);
    decimal_line(planline,"RESET SECTORS: ",FWSC_PLAN_RESET_COUNT);textline(128,planline,0xffff,1);
    decimal_line(planline,"NONBLANK RESET: ",inspect_plan.reset_nonblank);textline(140,planline,0xffff,1);
    textline(152,"HYBRID PROFILE MATCH",0x07e0,1);
    textline(164,"NO FLASH WRITES",0xfd20,1);
    textline(184,"POWER OFF / ON TO EXIT",0xffff,1);
#else
#ifdef PHASE3_DEVICE
    textline(66,"DEVICE MATCH OK",0x07e0,2);
#elif defined(PHASE3_DEEP)
    textline(66,"FWSC APP OK",0x07e0,2);
#else
    textline(66,"FWSC READ OK",0x07e0,2);
#endif
    char id[33];memcpy(id,inspect_info.identity,sizeof id);
    for(unsigned i=0;i<32&&id[i];i++)if(id[i]=='_')id[i]=' ';
    textline(92,id,0xffff,1);
    char line[40];
#ifdef PHASE3_DEEP
    static const char hex[]="0123456789ABCDEF";
    char keyline[]="PKG KEY: 0000";
    for(unsigned i=0;i<4;i++)keyline[9+i]=hex[(inspect_app.package_key>>(12u-4u*i))&15u];
    textline(104,keyline,0xffff,1);
#ifdef PHASE3_DEVICE
    char devline[]="DEVICE KEY: 0000";
    for(unsigned i=0;i<4;i++)devline[12+i]=hex[(inspect_device.effective_key>>(12u-4u*i))&15u];
    textline(116,devline,0x07e0,1);
    char jedec[]="JEDEC: 000000";
    for(unsigned i=0;i<6;i++)jedec[7+i]=hex[(inspect_hw.jedec>>(20u-4u*i))&15u];
    textline(128,jedec,0xffff,1);
    decimal_line(line,"FLASH BYTES: ",inspect_device.capacity);textline(140,line,0xffff,1);
    textline(152,"BOOT HEAD AND KEY RECORD OK",0x07e0,1);
    textline(164,"READ ONLY - NOT INSTALL READY",0xfd20,1);
    textline(184,"POWER OFF / ON TO EXIT",0xffff,1);
#else
    decimal_line(line,"APP BYTES: ",inspect_app.app_size);textline(116,line,0xffff,1);
    decimal_line(line,"CFG BYTES: ",inspect_app.cfg_size);textline(128,line,0xffff,1);
    textline(140,"APP FILE CRCS AND LAYOUT OK",0x07e0,1);
    textline(152,inspect_app.area_crc_match?"AREA CRC MATCH":"AREA CRC UNVERIFIED",0xffff,1);
    textline(164,"READ ONLY - NOT INSTALL READY",0xfd20,1);
    textline(184,"POWER OFF / ON TO EXIT",0xffff,1);
#endif
#else
    decimal_line(line,"FLASH BYTES: ",inspect_info.members[inspect_info.flash_index].size);textline(108,line,0xffff,1);
    textline(124,"FLASH CRC AND HEADER OK",0x07e0,1);
    decimal_line(line,"OTHER CRC UNVERIFIED: ",inspect_info.raw_crc_mismatches);textline(140,line,0xffff,1);
    textline(156,"READ ONLY - NOT INSTALL READY",0xfd20,1);
    textline(174,"POWER OFF / ON TO EXIT",0xffff,1);
#endif
 #endif /* PHASE4_PLAN */
    for(;;){fm1_wdt_feed();fm1_delay_ms(100);}
}
#endif
#endif
/* FM1 PLAY scan, documented in m-bootloader board.rs and SPEC section 8.
 * Explicit physical confirmation prevents automatic host-mode entry while a PC
 * cable is still connected. Confirm only AFTER removing the PC cable. */
#define PA(off) (*(volatile uint32_t *)(0x50000u+(off)))
#define PH(off) (*(volatile uint32_t *)(0x501c0u+(off)))
static void pa_level(unsigned pin,int high){if(high)PA(0)|=1u<<pin;else PA(0)&=~(1u<<pin);}
static void key_init(void){
    const uint32_t outs=(1u<<1)|(1u<<3)|(1u<<4)|(1u<<9)|(1u<<10), in=(1u<<6)
#ifdef ML_FWSC_BROWSER
        |1u|(1u<<8)
#endif
        ;
    PA(0)&=~outs;PA(8)&=~outs;PA(8)|=in;PA(12)|=in;PA(16)|=in;PA(20)&=~in;
    PH(0)&=~((1u<<6)|(1u<<9));PH(8)&=~((1u<<6)|(1u<<9));
}
static void shift(uint16_t word){for(int i=15;i>=0;i--){pa_level(4,(word>>i)&1);pa_level(3,1);__asm__ volatile("csync" ::: "memory");pa_level(3,0);}pa_level(1,1);__asm__ volatile("csync" ::: "memory");pa_level(1,0);}
static int play_down(void){shift(0xfbffu);fm1_delay_us(10);int down=!(PA(4)&(1u<<6));shift(0xffffu);return down;}
static int confirm_hold(unsigned hold_ticks){
    unsigned release=0,held=0;
    /* At most 120 seconds; release first, then hold PLAY for hold_ticks * 10 ms. */
    for(unsigned i=0;i<12000;i++){int down=play_down();if(release<10)release=down?0:release+1;else if(down){if(++held>=hold_ticks)return 1;}else held=0;fm1_wdt_feed();fm1_delay_ms(10);}
    return 0;
}
#ifdef ML_FWSC_BROWSER
static ml_browser_page browser_page;
static const ml_browser_file *browser_selected;
static uint32_t browser_index,browser_view_top;
static void browser_alias_line(char line[40],const ml_browser_file *f){
    const char prefix[]="ALIAS: ";
    unsigned i=0,j=0;
    while(prefix[i]){line[i]=prefix[i];i++;}
    while(f->alias[j]&&i<39u)line[i++]=f->alias[j++];
    line[i]=0;
}
/* SELECT's two contacts (PA0, cols 0/1), OCT keys (PA8, same cols).
 * The shift words match the FM1 matrix HAL, including its auxiliary bits. */
static unsigned browser_input(unsigned *enc){
    shift(0xf7feu);fm1_delay_us(10);uint32_t a=~PA(4);
    shift(0xeffdu);fm1_delay_us(10);uint32_t b=~PA(4);
    *enc=((a&1u)<<1)|(b&1u);
    return (unsigned)play_down()|((a&(1u<<8))?2u:0u)|((b&(1u<<8))?4u:0u);
}
/* Keep transport and SPI reader alive on a harmless pre-write cancellation.
 * The next attempt will parse and compare everything again. */
static ml_browser_dialog_event browser_dialog_wait(int allow_install){
    ml_browser_dialog_keys dialog={0};
    uint32_t start=fm1_ticks();
    for(;;){
        unsigned enc,buttons=browser_input(&enc);
        uint32_t elapsed=(uint32_t)(fm1_ticks()-start)/(1000u*FM1_TICKS_PER_US);
        ml_browser_dialog_event ev=ml_browser_dialog_tick(&dialog,buttons,elapsed,allow_install);
        if(ev!=ML_DIALOG_WAIT)return ev;
        fm1_wdt_feed();fm1_delay_ms(1);
    }
}
static void browser_discard_preflight(void){
    /* Never keep a prepared install or write permission across a return. */
    ml_device_disarm();
    memset(&install_state,0,sizeof install_state);
    memset(&inspect_plan,0,sizeof inspect_plan);
    browser_selected=0;
}
static void browser_row(uint32_t index,uint32_t count,uint32_t top,uint32_t selected){
    if(index<top||index>=top+ML_BROWSER_ROWS)return;
    char line[41]={0};
    if(index<count&&ml_browser_contains(&browser_page,index)){
        const char *name=browser_page.files[index-browser_page.base].name;
        unsigned n=0;while(name[n]&&n<ML_BROWSER_NAME-1u)n++;
        if(n<=38u){for(unsigned i=0;i<n;i++)line[i+1u]=name[i];}
        else {
            for(unsigned i=0;i<30u;i++)line[i+1u]=name[i];
            line[31]=line[32]=line[33]='.';
            for(unsigned i=0;i<5u;i++)line[34u+i]=name[n-5u+i];
        }
        line[0]=' ';
    }
    unsigned y=100u+(index-top)*14u;
    textline_bg(y,line,index==selected?0xffff:0xbdf7,index==selected?0x0340:0,1);
}
static void browser_selection(uint32_t index,uint32_t count,uint32_t top,uint32_t old,uint32_t oldtop){
    char line[40],tail[40];
    decimal_line(line,"FILE ",index+1u);decimal_line(tail," OF ",count);
    unsigned i=0,j=0;while(line[i])i++;
    while(tail[j]&&i<39u)line[i++]=tail[j++];
    line[i]=0;textline(86,line,0xffff,1);
    if(top!=oldtop||old>=count){
        for(unsigned row=0;row<ML_BROWSER_ROWS;row++)browser_row(top+row,count,top,index);
    }else{
        browser_row(old,count,top,index);
        browser_row(index,count,top,index);
    }
    browser_alias_line(line,&browser_page.files[index-browser_page.base]);textline(184,line,0xbdf7,1);
}
static void browser_screen(uint32_t index,uint32_t count,uint32_t top){
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"SELECT FIRMWARE",0x07e0,2);
    browser_selection(index,count,top,count,top);
    textline(198,"SELECT / OCT +/- - BROWSE",0xffff,1);
    textline(210,"PRESS AND RELEASE PLAY - CHECK",0xffff,1);
    textline(222,"POWER OFF TO EXIT",0xfd20,1);
}
static void browser_dry_run(void){
    ml_device_disarm();
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"DRY RUN OK",0x07e0,2);
    char line[40],id[33];memcpy(id,inspect_info.identity,sizeof id);
    for(unsigned i=0;i<32&&id[i];i++)if(id[i]=='_')id[i]=' ';
    textline(86,id,0xffff,1);
    browser_alias_line(line,browser_selected);textline(96,line,0xffff,1);
    decimal_line(line,"APP SECTORS: ",inspect_plan.app_sectors);textline(108,line,0xffff,1);
    decimal_line(line,"RESOURCE SECTORS: ",inspect_plan.resource_sectors);textline(120,line,0xffff,1);
    decimal_line(line,"CHANGE: ",inspect_plan.changed);textline(132,line,0xffff,1);
    textline(150,"DEVICE MATCH OK",0x07e0,1);
    textline(162,"NO BEFORE.BIN - WRITE DISABLED",0xfd20,1);
    textline(174,"NO FLASH WRITES",0x07e0,1);
    char jedec[]="JEDEC: 000000";const char hex[]="0123456789ABCDEF";
    for(unsigned i=0;i<6;i++)jedec[7+i]=hex[(inspect_hw.jedec>>(20u-4u*i))&15u];
    textline(186,jedec,0xbdf7,1);
    textline(202,"OCT +/- - BACK TO LIST",0xffff,1);
    textline(214,"120 SEC - AUTO BACK TO LIST",0xffff,1);
    textline(226,"POWER OFF TO EXIT",0xfd20,1);
    (void)browser_dialog_wait(0); /* PLAY never authorizes a dry run. */
}
static void browser_check(ml_browser_rc rc){
    if(rc==ML_BROWSER_AMBIGUOUS)result("READ FAILED","AMBIGUOUS FILE ENTRIES",0);
    if(rc==ML_BROWSER_CHANGED)result("READ FAILED","DIRECTORY CHANGED - RESTART",0);
    if(rc!=ML_BROWSER_OK||sie_fault)result("READ FAILED","BAD DIRECTORY CHAIN",0);
}
static const ml_browser_file *browser_select(sqfat_t *fat,uint32_t root){
    uint32_t count=browser_page.total,index=browser_index,top=browser_view_top;
    if(!ml_browser_contains(&browser_page,index))browser_check(ML_BROWSER_CHANGED);
    ml_browser_keys keys={0};browser_screen(index,count,top);
    for(;;){
        unsigned enc,buttons=browser_input(&enc);
        ml_browser_event ev=ml_browser_tick(&keys,buttons,enc);
        if(ev==ML_KEY_SELECT){
            const ml_browser_file *selected=&browser_page.files[index-browser_page.base];
            textline(198,"RECHECKING FILE ENTRY",0xffff,1);
            browser_check(ml_browser_validate(fat,root,selected,count));
            browser_index=index;browser_view_top=top;
            return selected;
        }
        if(ev==ML_KEY_NEXT||ev==ML_KEY_PREV){
            uint32_t old=index,oldtop=top;
            if(ev==ML_KEY_NEXT)index=(index==count-1u)?0u:index+1u;
            else index=index?index-1u:count-1u;
            if(!ml_browser_contains(&browser_page,index)){
                /* Load the next alphabetical batch only at its boundary.
                 * At wrap, FIRST/LAST use a NULL anchor. */
                int reverse=ev==ML_KEY_PREV;
                const ml_browser_file *anchor=0;
                if((reverse&&old!=0u)||(!reverse&&old!=count-1u))
                    anchor=&browser_page.files[reverse?0:browser_page.used-1u];
                textline(198,"LOADING MORE FILES",0xffff,1);
                browser_check(ml_browser_load(fat,root,&browser_page,anchor,reverse));
                if(browser_page.total!=count||!ml_browser_contains(&browser_page,index))
                    browser_check(ML_BROWSER_CHANGED);
                top=reverse&&browser_page.used>ML_BROWSER_ROWS?
                    browser_page.base+browser_page.used-ML_BROWSER_ROWS:browser_page.base;
                /* Force redraw after replacing the cache. */
                browser_selection(index,count,top,count,oldtop);
                textline(198,"SELECT / OCT +/- - BROWSE",0xffff,1);
                /* Contacts may have advanced while reading the directory;
                 * relearn their state rather than invent a detent. */
                keys.enc_started=0;
            }else{
                top=ml_browser_top(top,index);
                if(top<browser_page.base)top=browser_page.base;
                if(index!=old)browser_selection(index,count,top,old,oldtop);
            }
        }
        fm1_wdt_feed();fm1_delay_ms(1);
    }
}
#endif
#ifdef PHASE4_INSTALL
typedef struct {sqfat_file_t *package,*before;} install_context;
static int install_source(void *ctx,uint32_t addr,uint8_t *out){
    install_context *c=ctx;
#ifdef ML_STANDARD_INSTALL
    return ml_standard_sector(inspect_read_at,c->package,c->package->size,&inspect_work,&inspect_info,&inspect_plan,addr,out)!=FWSC_OK;
#else
    return fwsc_plan_sector(inspect_read_at,c->package,c->package->size,&inspect_work,&inspect_info,&inspect_plan,addr,out)!=FWSC_OK;
#endif
}
static int install_backup(void *ctx,uint32_t addr,uint8_t *out,uint32_t n){
    install_context *c=ctx;return inspect_read_at(c->before,addr,out,n);
}
static int install_end(sqfat_file_t *file){
    uint8_t last;
    if(file->pos!=file->size&&inspect_read_at(file,file->size-1,&last,1))return -1;
    return file->pos!=file->size||sf_next(file->fat,file->cluster)<0x0ffffff8u||sie_fault;
}
#ifndef PHASE4_PREFLIGHT_ONLY
static void install_progress(void *ctx,uint32_t addr){
    (void)ctx;if(addr==ML_CAPACITY){probe_status("VERIFYING ALL 256 SECTORS");return;}
    char line[40];decimal_line(line,"WRITING SECTOR: ",addr/ML_SECTOR);
    textline(112,line,0xffff,1);
}
__attribute__((noreturn)) static void install_failed(const char *why){
    ml_device_disarm();ml_device_close();fm1_usb_host_off();
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"INSTALL STOPPED",0xf800,2);
    textline(92,why,0xffff,1);
    char line[40];decimal_line(line,"SECTOR: ",install_state.at/ML_SECTOR);textline(104,line,0xffff,1);
#ifdef PHASE4_ONE_SECTOR
    textline(128,"RESET SECTOR MAY BE LOST",0xfd20,1);
    textline(144,"APP AND BOOT OUTSIDE WRITE RANGE",0xffff,1);
    textline(164,"REPORT THIS SCREEN",0xffff,1);
#else
    textline(128,"FLASH MAY BE INCOMPLETE",0xfd20,1);
    textline(144,"DO NOT BOOT NORMALLY",0xfd20,1);
    textline(164,"USE PC DOWNLOAD RECOVERY",0xffff,1);
#endif
    for(;;){fm1_wdt_feed();fm1_delay_ms(100);}
}
#endif /* !PHASE4_PREFLIGHT_ONLY */
#endif
extern uint32_t _bss_start[],_bss_end[];
__attribute__((noreturn)) void probe_main(void){
    fm1_core1_stop();for(uint32_t *p=_bss_start;p<_bss_end;p++)*p=0;
    fm1_wdt_stop();fm1_time_init();fm1_usb_host_off();
    lcd_init();
#ifdef ML_USB_BACKUP_TEST
    textline(8,"MASHINA LOADER P9A",0xfd20,2);
#elif defined(PHASE2_RAM)
#ifdef ML_USB_APP_CHAIN
#ifdef ML_USB_AUTO_CHAIN
    textline(8,"MASHINA BOOT P9B",0xfd20,2);
#else
    textline(8,"MASHINA BOOT P8",0xfd20,2);
#endif
#else
    textline(8,"MASHINA LOADER P2",0xfd20,2);
#endif
#elif defined(PHASE3_RAM)
#if defined(ML_USB_AUTO_BACKUP)
    textline(8,"MASHINA LOADER P9B",0xfd20,2);
#elif defined(ML_USB_APP_START)
    textline(8,"MASHINA LOADER P8",0xfd20,2);
#elif defined(ML_FWSC_BROWSER)
    textline(8,"MASHINA LOADER P7B",0xfd20,2);
#elif defined(ML_STANDARD_INSTALL)
    textline(8,"MASHINA LOADER P7A",0xfd20,2);
#elif defined(ML_SUM1_TRANSITION)
    textline(8,"MASHINA LOADER P6B",0xfd20,2);
#elif defined(ML_MASHINA_CLEAN_POOL)
    textline(8,"MASHINA LOADER P5B",0xfd20,2);
#elif defined(ML_MASHINA_TRANSITION)
    textline(8,"MASHINA LOADER P5A",0xfd20,2);
#elif defined(PHASE4_FULL_TEST)
    textline(8,"MASHINA LOADER P4D",0xfd20,2);
#elif defined(PHASE4_ONE_SECTOR)
    textline(8,"MASHINA LOADER P4C",0xfd20,2);
#elif defined(PHASE4_INSTALL)
    textline(8,"MASHINA LOADER P4B",0xfd20,2);
#elif defined(PHASE4_PLAN)
    textline(8,"MASHINA LOADER P4A",0xfd20,2);
#elif defined(PHASE3_DEVICE)
    textline(8,"MASHINA LOADER P3C",0xfd20,2);
#elif defined(PHASE3_DEEP)
    textline(8,"MASHINA LOADER P3B",0xfd20,2);
#else
    textline(8,"MASHINA LOADER P3",0xfd20,2);
#endif
#else
    textline(8,"MASHINA LOADER",0xfd20,2);
#endif
#if defined(ML_USB_BACKUP_TEST)
    textline(32,"USB BACKUP ONLY - NO NOR WRITES",0xffff,1);
#elif defined(ML_USB_APP_CHAIN)
    textline(32,"USB BOOTSTRAP - RAM TEST",0xfd20,1);
#elif defined(ML_USB_AUTO_BACKUP)
    textline(32,"AUTO BACKUP - EXPERIMENTAL",0x07e0,1);
#elif defined(ML_USB_APP_START)
    textline(32,"STARTED FROM USB - EXPERIMENTAL",0x07e0,1);
#elif defined(ML_STANDARD_INSTALL)
    textline(32,"STANDARD FWSC - EXPERIMENTAL",0xfd20,1);
#elif defined(ML_SUM1_TRANSITION)
    textline(32,"EXPERIMENTAL - MASHINA TO SUM1",0xfd20,1);
#elif defined(ML_MASHINA_TRANSITION)
    textline(32,"EXPERIMENTAL - HYBRID TO MASHINA",0xfd20,1);
#elif defined(PHASE4_FULL_TEST)
    textline(32,"EXPERIMENTAL - FULL APP INSTALL",0xfd20,1);
#elif defined(PHASE4_ONE_SECTOR)
    textline(32,"EXPERIMENTAL - ONE SECTOR TEST",0xfd20,1);
#elif defined(PHASE4_INSTALL) && !defined(PHASE4_PREFLIGHT_ONLY)
    textline(32,"EXPERIMENTAL - INSTALL TEST",0xfd20,1);
#else
    textline(32,"RAM ONLY - NO FLASH WRITES",0xffff,1);
#endif
    key_init();
#ifndef ML_USB_APP_START
    textline(64,"REMOVE PC USB CABLE",0xffff,1);textline(80,"ATTACH POWERED OTG AND STICK",0xffff,1);textline(96,"HOLD PLAY - 120 SEC LIMIT",0xffff,1);
    if(!confirm_hold(30))result("TEST CANCELLED","NO PLAY CONFIRMATION",0);
#else
    /* Entered from the verified USB bootstrap: stick is already attached.
     * No PC disconnect prompt. Browser still requires release before selection,
     * and write confirmation is separately gated by the full backup. */
    textline(64,"STARTING USB INSTALLER",0xffff,1);
#endif
#if defined(ML_USB_BACKUP_TEST)
    backup_test();
#elif defined(PHASE2_RAM)
#ifdef ML_USB_APP_CHAIN
    probe_status("READING LOADER/LOADER.BIN");
    uint32_t n=ml_usb_stage2();
    const uint8_t *payload=(const uint8_t *)(uintptr_t)ML_APP_ADDRESS;
    if(n!=expected_app_size)result("READ FAILED","MISSING OR WRONG SIZE LOADER.BIN",0);
    if(!ml_app_valid(payload,n))result("READ FAILED","BAD APP1 TRAILER OR CRC",0);
    uint8_t digest[32];ml_sha256(payload,n,digest);
    if(memcmp(digest,expected_app_sha256,sizeof digest))
        result("READ FAILED","LOADER SHA256 DOES NOT MATCH",0);
    probe_status("USB LOADER VERIFIED");
    fm1_delay_ms(300);
    __asm__ volatile("csync\n\tssync" ::: "memory");
    void (*volatile entry)(uint32_t)=(void (*)(uint32_t))(uintptr_t)payload;
    entry(60);
    result("LOADER RETURNED","POWER OFF / ON TO EXIT",0);
#else
    probe_status("READING LOADER/LOADER.BIN");
    /* The very same C USB bootstrap linked into the measured candidate.
     * Its bounded read destination ends exactly where this RAM harness begins. */
    uint32_t n=ml_usb_stage2();
    uint8_t *const payload=(uint8_t *)(uintptr_t)0x01c28000u;
    if(n!=sizeof expected_stage2)result("READ FAILED","MISSING OR WRONG SIZE LOADER.BIN",0);
    const uint8_t *trailer=payload+n-8;
    uint16_t crc=0;
    for(uint32_t i=0;i<n-8;i++){
        crc^=(uint16_t)payload[i]<<8;
        for(unsigned b=0;b<8;b++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0));
    }
    if(memcmp(trailer,"STG2",4)||crc!=(uint16_t)(trailer[4]|(uint16_t)trailer[5]<<8)||trailer[6]!=1||trailer[7]!=1)
        result("READ FAILED","BAD STAGE2 TRAILER",0);
    /* Unlike the future resident loader, a hardware test must not execute just
     * any correctly checksummed file. Only the exact harmless companion is allowed. */
    if(memcmp(payload,expected_stage2,n))result("READ FAILED","FIXTURE BYTES DO NOT MATCH",0);
    __asm__ volatile("csync\n\tssync" ::: "memory");
    uint32_t (*volatile entry)(uint32_t)=(uint32_t (*)(uint32_t))(uintptr_t)payload;
    if(entry(60)!=0x4d4c4f4bu)result("EXECUTION ERROR","FIXTURE RETURNED WRONG VALUE",0);
    result("USB STAGE2 OK","32768 BYTES VERIFIED AND RUN",1);
#endif
#elif defined(PHASE3_RAM)
#ifdef PHASE4_INSTALL
    /* Initialize SPI before mounting USB; then prove simultaneous read
     * compatibility with the complete actual backup before write arming. */
    probe_status("CHECKING DEVICE FLASH");
    if(ml_device_open(&inspect_hw)||!ml_device_supported_read(inspect_hw.jedec,inspect_hw.capacity)){
        ml_device_close();result("DEVICE REJECTED","UNSUPPORTED NOR OR EFUSE",0);
    }
#endif
    probe_status("USB HOST START");
    int mounted=0;for(unsigned i=0;i<3;i++){sie_fault=0;if(!us_mount()&&!sie_fault){mounted=1;break;}fm1_usb_host_off();us_wait_ms(300);}
    if(!mounted)result("USB ERROR",sie_fault?"SIE ACCESS FAILED":us_err,0);
#ifdef ML_USB_AUTO_BACKUP
    sqfat_t fat={.blocks=us_blocks,.sec=us_sec,.read=read_sector,.write=backup_write_sector,.flush=backup_flush};
#else
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,read_sector,0};
#endif
    uint32_t folder=0,size=0,first=0;
    if(sf_mount(&fat))result("READ FAILED","FAT32 MOUNT FAILED",0);
#ifdef ML_FWSC_BROWSER
    uint32_t firmware_dir=0;
    probe_status("SCANNING FIRMWARE FOLDER");
    if(probe_find(&fat,fat.root,"FIRMWARE   ",1,&firmware_dir,&size))
        result("READ FAILED","MISSING /FIRMWARE FOLDER",0);
    browser_check(ml_browser_load(&fat,firmware_dir,&browser_page,0,0));
    if(!browser_page.total)result("NO FWSC FILES","COPY .FWSC INTO /FIRMWARE",0);
    /* On timeout or explicit back, re-enter the browser, not the RAM
     * bootstrap. Any subsequent selection constructs fresh file handles
     * and repeats package, hardware, plan and backup validation. */
    for(;;){
    browser_selected=browser_select(&fat,firmware_dir);
    first=browser_selected->first;size=browser_selected->size;
    if(!sf_cluster(&fat,first)||!size||size>FWSC_MAX_BYTES)
        result("FILE REJECTED","INVALID FILE SIZE OR CLUSTER",0);
    lcd_fill(0,64,240,176,0);lcd_sync();
    char alias_line[40];browser_alias_line(alias_line,browser_selected);
    textline(80,alias_line,0xffff,1);
#else
    if(probe_find(&fat,fat.root,"LOADER     ",1,&folder,&size)||
       probe_find(&fat,folder,"TEST    FWS",0,&first,&size))
        result("READ FAILED","MISSING LOADER/TEST.FWS",0);
#endif
#ifdef ML_USB_AUTO_BACKUP
check_selected_again: ;
#endif
    probe_status("CHECKING FWSC - PLEASE WAIT");
    sqfat_file_t file={&fat,first,first,0,size};
#ifdef ML_SUM1_TRANSITION
    probe_status("CHECKING SUM1 RELEASE HASH");
    if(ml_sum1_release_check(inspect_read_at,&file,size))
        result("FWSC REJECTED","USE OFFICIAL SUM1 V0.8.11",0);
#endif
    fwsc_rc rc=fwsc_inspect(inspect_read_at,&file,size,&inspect_work,&inspect_info);
    if(rc!=FWSC_OK)result("FWSC REJECTED",fwsc_error(rc),0);
#ifdef PHASE3_DEEP
    probe_status("CHECKING DECRYPTED APP");
    rc=fwsc_inspect_app(inspect_read_at,&file,size,&inspect_work,&inspect_info,&inspect_app);
    if(rc!=FWSC_OK)result("APP REJECTED",fwsc_error(rc),0);
#endif
#ifdef PHASE4_PLAN
    probe_status("PREPARING SECTOR PLAN");
#ifdef ML_STANDARD_INSTALL
    rc=ml_standard_prepare(inspect_read_at,&file,size,&inspect_work,&inspect_info,&inspect_app,&inspect_plan);
#else
    rc=fwsc_prepare_plan(inspect_read_at,&file,size,&inspect_work,&inspect_info,&inspect_app,&inspect_plan);
#endif
    if(rc!=FWSC_OK)result("PLAN REJECTED",fwsc_error(rc),0);
#endif
    if(file.pos!=size||sf_next(&fat,file.cluster)<0x0ffffff8u||sie_fault)
        result("READ FAILED","BAD FILE CLUSTER CHAIN",0);
#ifdef PHASE4_INSTALL
    uint32_t before_first=0,before_size=0;
#ifndef ML_FWSC_BROWSER
    if(probe_find(&fat,folder,"BEFORE  BIN",0,&before_first,&before_size)||before_size!=ML_CAPACITY)
        result("BACKUP REQUIRED","LOADER/BEFORE.BIN - 1 MIB",0);
#endif
    probe_status("CHECKING DEVICE AND KEY");
    rc=fwsc_check_device(ml_device_read,0,inspect_hw.capacity,inspect_hw.efuse_key,&inspect_app,
                         inspect_info.members[inspect_info.flash_index].size,&inspect_device);
    if(rc!=FWSC_OK){ml_device_close();result("DEVICE REJECTED",fwsc_error(rc),0);}
#ifdef ML_STANDARD_INSTALL
    rc=ml_standard_compare(ml_device_read,0,&inspect_work,&inspect_device,&inspect_plan);
#else
    rc=fwsc_compare_plan(ml_device_read,0,&inspect_work,&inspect_device,&inspect_plan);
#endif
    if(rc!=FWSC_OK){ml_device_close();result("PLAN REJECTED",fwsc_error(rc),0);}
#ifdef ML_FWSC_BROWSER
    uint32_t ignored_size=0;
    int found=probe_find(&fat,fat.root,"LOADER     ",1,&folder,&ignored_size);
#ifdef ML_USB_AUTO_BACKUP
    if(found||sie_fault){ml_device_close();result("BACKUP REJECTED","INVALID LOADER DIRECTORY",0);}
    if(!ml_device_supported_write(inspect_hw.jedec,inspect_hw.capacity)||ml_device_check_write_ready()){
        ml_device_close();result("DEVICE REJECTED","FLASH STATE OR PROTECTION",0);
    }
    if(!inspect_plan.changed){
        lcd_fill(0,64,240,176,0);lcd_sync();
        textline(66,"NO CHANGES NEEDED",0x07e0,2);
        textline(96,"PACKAGE ALREADY MATCHES",0xffff,1);
        textline(116,"NO FM1 FLASH WRITES",0x07e0,1);
        textline(150,"OCT +/- - BACK TO LIST",0xffff,1);
        textline(164,"120 SEC - AUTO BACK TO LIST",0xffff,1);
        textline(180,"POWER OFF TO EXIT",0xfd20,1);
        (void)browser_dialog_wait(0);
        browser_discard_preflight();continue;
    }
    if(!backup_session.first){
        lcd_fill(0,64,240,176,0);lcd_sync();
        textline(66,"CREATING BACKUP",0xfd20,2);
        textline(88,"NO FM1 FLASH WRITES",0x07e0,1);
        textline(150,"DO NOT UNPLUG OR POWER OFF",0xfd20,1);
    }
    sqfat_file_t saved;
    int created=0;
    ml_backup_rc br=ml_backup_session_get(&fat,folder,&backup_session,ml_device_read,0,backup_progress,&saved,&created);
    if(br!=ML_BAK_OK||sie_fault)backup_error(br);
    if(created){
        /* The filesystem has just been written. Recheck the selected
         * directory entry and the complete package/plan from scratch. */
        browser_check(ml_browser_validate(&fat,firmware_dir,browser_selected,browser_page.total));
        lcd_fill(0,64,240,176,0);lcd_sync();
        goto check_selected_again;
    }
    before_first=saved.first;before_size=saved.size;
#else
    if(found==1&&!sie_fault){browser_dry_run();browser_discard_preflight();continue;}
    if(found||sie_fault)result("BACKUP REJECTED","INVALID LOADER DIRECTORY",0);
    found=probe_find(&fat,folder,"BEFORE  BIN",0,&before_first,&before_size);
    if(found==1&&!sie_fault){browser_dry_run();browser_discard_preflight();continue;}
    if(found||sie_fault||before_size!=ML_CAPACITY)
        result("BACKUP REJECTED","LOADER/BEFORE.BIN - 1 MIB",0);
#endif
#endif
    if(!ml_device_supported_write(inspect_hw.jedec,inspect_hw.capacity)){
        ml_device_close();result("DEVICE REJECTED","UNSUPPORTED WRITE GEOMETRY",0);
    }
    sqfat_file_t before={&fat,before_first,before_first,0,before_size};
    install_context ictx={&file,&before};
#ifdef PHASE4_PREFLIGHT_ONLY
    ml_install_io io={&ictx,install_source,install_backup,ml_device_read,0,0,0};
#else
    ml_install_io io={&ictx,install_source,install_backup,ml_device_read,ml_device_erase,ml_device_program,install_progress};
#endif
    probe_status("CHECKING FULL BACKUP");
#ifdef ML_STANDARD_INSTALL
    ml_install_rc ir=ml_install_prepare_standard(&io,&install_state,&inspect_plan);
#else
    ml_install_rc ir=ml_install_prepare(&io,&install_state);
#endif
    if(ir!=ML_INSTALL_OK){ml_device_close();result("PREFLIGHT FAILED",ml_install_error(ir),0);}
#ifdef ML_SUM1_TRANSITION
    probe_status("RECHECKING SUM1 RELEASE HASH");
    if(ml_sum1_release_check(inspect_read_at,&file,size)){
        ml_device_close();result("PREFLIGHT FAILED","SUM1 RELEASE HASH MISMATCH",0);
    }
#endif
    if(install_end(&file)||install_end(&before)){ml_device_close();result("PREFLIGHT FAILED","BAD FILE CLUSTER CHAIN",0);}
    if(install_state.changed!=inspect_plan.changed||install_state.reset_nonblank!=inspect_plan.reset_nonblank||
       ml_device_check_write_ready()){
        ml_device_close();result("PREFLIGHT FAILED","FLASH STATE OR PROTECTION",0);
    }
#ifdef PHASE4_PREFLIGHT_ONLY
    ml_device_close();
#else
    /* No write-enable/erase/program before a separate physical confirmation.
     * The original browser selection or transport confirmation is never sufficient. */
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"BACKUP MATCH OK",0x07e0,2);
#ifdef PHASE4_ONE_SECTOR
    textline(90,"TEST SECTOR: 0D6000",0xffff,1);
    textline(102,"ERASE + RESTORE ORIGINAL",0xffff,1);
    textline(120,"ONLY THIS RESET SECTOR",0xfd20,1);
#else
    char line[40];
#ifdef ML_STANDARD_INSTALL
    char id[33];memcpy(id,inspect_info.identity,sizeof id);
    for(unsigned i=0;i<32&&id[i];i++)if(id[i]=='_')id[i]=' ';
    textline(86,id,0xffff,1);
#ifdef ML_FWSC_BROWSER
    browser_alias_line(line,browser_selected);textline(96,line,0xffff,1);
#endif
    decimal_line(line,"PACKAGE TO WRITE: ",install_state.changed);textline(106,line,0xffff,1);
    decimal_line(line,"RESOURCE SECTORS: ",inspect_plan.resource_sectors);textline(116,line,0xffff,1);
    textline(126,"PACKAGE MAY OVERWRITE DATA",0xfd20,1);
    textline(135,"OLD DATA MAY BE INCOMPATIBLE",0xfd20,1);
#else
    decimal_line(line,"APP TO WRITE: ",install_state.changed);textline(90,line,0xffff,1);
    decimal_line(line,"RESET TO ERASE: ",install_state.reset_nonblank);textline(102,line,0xffff,1);
#if defined(ML_SUM1_TRANSITION)
    textline(120,"CLEAN SUM1 SETTINGS - LOSES DATA",0xfd20,1);
#elif defined(ML_MASHINA_CLEAN_POOL)
    textline(120,"CLEAN PROJECT POOL - LOSES DATA",0xfd20,1);
#else
    textline(120,"CLEAN INSTALL - LOSES DATA",0xfd20,1);
#endif
#endif /* standard */
#endif /* one sector */
#ifdef ML_FWSC_BROWSER
    textline(144,"PRESS AND RELEASE PLAY TO INSTALL",0xffff,1);
    textline(156,"OCT +/- - BACK TO LIST",0xffff,1);
    textline(168,"120 SEC - AUTO BACK TO LIST",0xffff,1);
    textline(180,"DO NOT REMOVE USB AFTER START",0xfd20,1);
#ifdef ML_USB_AUTO_BACKUP
    char path[32];backup_path_line(path);textline(192,path,0x07e0,1);
#endif
#else
    textline(144,"RELEASE THEN HOLD PLAY 2 SEC",0xffff,1);
    textline(158,"120 SEC LIMIT - OR POWER OFF",0xffff,1);
    textline(170,"DO NOT REMOVE USB AFTER START",0xfd20,1);
#endif
#ifdef ML_STANDARD_INSTALL
    if(inspect_hw.jedec==0xb36014u){
#ifdef ML_USB_AUTO_BACKUP
        textline(206,"B36014 - EXPERIMENTAL WRITE",0xfd20,1);
        textline(218,"NEW CHIP - NOT HARDWARE TESTED",0xfd20,1);
#else
        textline(194,"B36014 - EXPERIMENTAL WRITE",0xfd20,1);
        textline(206,"NEW CHIP - NOT HARDWARE TESTED",0xfd20,1);
#endif
    }
#endif
#ifdef ML_FWSC_BROWSER
    if(browser_dialog_wait(1)!=ML_DIALOG_INSTALL){
        browser_discard_preflight();
        continue;
    }
#else
    if(!confirm_hold(200)){ml_device_close();result("TEST CANCELLED","NO FLASH WRITES",0);}
#endif
#ifdef ML_USB_AUTO_BACKUP
    /* Confirmation is distinct from actual NOR authorization. The newly
     * saved same-session backup must still reopen and match every byte. */
    lcd_fill(0,64,240,176,0);lcd_sync();
    textline(66,"CHECKING BACKUP",0xfd20,2);
    textline(88,"NO FM1 FLASH WRITES",0x07e0,1);
    textline(150,"DO NOT UNPLUG OR POWER OFF",0xfd20,1);
    ml_backup_rc final_backup=ml_backup_session_match(&fat,folder,&backup_session,ml_device_read,0,backup_progress,&before);
    if(final_backup!=ML_BAK_OK||sie_fault)backup_error(final_backup);
#endif
#ifdef ML_STANDARD_INSTALL
    if(ml_device_arm_standard(install_state.allowed)){
#else
    if(ml_device_arm()){
#endif
        ml_device_close();result("PREFLIGHT FAILED","FLASH NOT WRITE READY",0);
    }
    lcd_fill(0,64,240,176,0);lcd_sync();
    #ifdef PHASE4_ONE_SECTOR
    textline(66,"TESTING SECTOR",0xfd20,2);
    #else
    textline(66,"INSTALLING",0xfd20,2);
    #endif
    textline(88,"DO NOT POWER OFF OR UNPLUG",0xfd20,1);
#ifdef PHASE4_ONE_SECTOR
    ir=ml_probe_restore(&io,&install_state);
    ml_device_disarm();
    if(ir!=ML_INSTALL_OK)install_failed(ml_install_error(ir));
#else
    ir=ml_install_execute(&io,&install_state);
    ml_device_disarm();
    if(ir!=ML_INSTALL_OK)install_failed(ml_install_error(ir));
    probe_status("VERIFYING ALL 256 SECTORS");
    ir=ml_install_verify(&io,&install_state);
    if(ir!=ML_INSTALL_OK)install_failed(ml_install_error(ir));
#endif
    if(install_end(&file)||install_end(&before))install_failed("BAD FINAL FILE CHAIN");
    ml_device_close();
#endif /* PHASE4_PREFLIGHT_ONLY */
#ifdef ML_FWSC_BROWSER
    break; /* Only a completed actual install exits the selection loop. */
    }
#endif
#elif defined(PHASE3_DEVICE)
    // The stick is fully checked; stop USB host before touching SPI0.
    fm1_usb_host_off();probe_status("CHECKING DEVICE FLASH AND KEY");
    int open_rc=ml_device_open(&inspect_hw);
    if(open_rc){ml_device_close();result("DEVICE REJECTED","NOR OR EFUSE READ FAILED",0);}
    rc=fwsc_check_device(ml_device_read,0,inspect_hw.capacity,inspect_hw.efuse_key,&inspect_app,
                         inspect_info.members[inspect_info.flash_index].size,&inspect_device);
    if(rc!=FWSC_OK){ml_device_close();result("DEVICE REJECTED",fwsc_error(rc),0);}
#ifdef PHASE4_PLAN
    probe_status("COMPARING FLASH SECTORS");
    rc=fwsc_compare_plan(ml_device_read,0,&inspect_work,&inspect_device,&inspect_plan);
    if(rc!=FWSC_OK){ml_device_close();result("PLAN REJECTED",fwsc_error(rc),0);}
#endif
    ml_device_close();
#endif
    inspect_success();
#else
    probe_status("USB HOST START");
    int mounted=0;for(unsigned i=0;i<3;i++){sie_fault=0;if(!us_mount()&&!sie_fault){mounted=1;break;}fm1_usb_host_off();us_wait_ms(300);}
    if(!mounted)result("USB ERROR",sie_fault?"SIE ACCESS FAILED":us_err,0);
    probe_status("READING LOADER/PROBE.BIN");
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,read_sector,0};
    uint8_t *const payload=(uint8_t *)(uintptr_t)0x01c50000u;
    enum probe_rc rc=probe_load(&fat,payload,expected_fixture);
    if(rc!=PROBE_OK){static const char *errors[]={"OK","FAT32 MOUNT FAILED","LOADER FOLDER INVALID","PROBE.BIN INVALID","WRONG FILE LENGTH","BAD FILE CLUSTER CHAIN","FIXTURE BYTES DO NOT MATCH"};result("READ FAILED",errors[rc],0);}
    /* No generic RAM execution: this can only run the exact byte-for-byte
     * code compiled into the current probe, at a separately reserved address. */
    fm1_usb_host_off();__asm__ volatile("csync\n\tssync" ::: "memory");
    uint32_t (*volatile entry)(void)=(uint32_t (*)(void))(uintptr_t)payload;
    if(entry()!=PROBE_RESULT)result("EXECUTION ERROR","FIXTURE RETURNED WRONG VALUE",0);
    result("USB RAM EXEC OK","2048 BYTES VERIFIED AND RUN",1);
#endif
    __builtin_unreachable();
}

