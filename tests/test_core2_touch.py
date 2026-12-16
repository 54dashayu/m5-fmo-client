"""Run the Core2 touch driver on a simulated FT6336U bus."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

main = Path(__file__).resolve().parents[1] / 'ui-preview-firmware/main'
with TemporaryDirectory() as folder:
    path = Path(folder)
    (path/'esp_err.h').write_text('typedef int esp_err_t;\n#define ESP_OK 0\n')
    (path/'esp_log.h').write_text('#define ESP_LOGE(...) ((void)0)\n')
    (path/'esp_timer.h').write_text('int64_t esp_timer_get_time(void);\n')
    (path/'probe.c').write_text("""
#include <assert.h>
#include "boards/core2/touch.c"
static int64_t clock_us;
static int x,y,n,fail;
int64_t esp_timer_get_time(void){return clock_us;}
int core2_i2c_init(void){return 0;}
int core2_i2c_read(uint8_t addr,uint8_t reg,uint8_t *p,size_t len){
 assert(addr==0x38 && reg==2 && len==5);
 p[0]=n;p[1]=x>>8;p[2]=x;p[3]=y>>8;p[4]=y;return fail;
}
static void check(int px,int py,int touches,int error,int mask){
 x=px;y=py;n=touches;fail=error;clock_us+=21000;
 assert(core2_touch_mask()==mask);
}
int main(void){
 core2_touch_init();
 check(50,220,1,0,1); x=160; assert(core2_touch_mask()==1);
 check(160,220,1,0,2);check(270,220,1,0,4);
 check(160,120,1,0,0);check(310,220,1,0,0);
 check(160,220,2,0,0);check(160,220,0,0,0);
 check(160,220,1,0,2);check(160,220,1,-1,0);
}
""")
    subprocess.run(['cc','-std=c11','-I',folder,'-I',main,path/'probe.c','-o',path/'probe'],check=True)
    subprocess.run([path/'probe'],check=True)
print('PASS Core2 touch driver: A/B/C, polling, edges, release, multitouch and bus error')
