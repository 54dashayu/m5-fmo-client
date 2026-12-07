"""Exercise full MQTT identity extraction, and prefixed profile crash recovery."""
import os,subprocess,tempfile,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1];main=root/'ui-preview-firmware/main'
src=(main/'device_web.c').read_text();helper=src[src.index('static bool certificate_login_call('):src.index('static bool discovery_identity(')]
# Ensure the tested value is used by both production login paths.
assert '.credentials.username=login_call' in src
assert 'ok=certificate_login_call(call)' in src
assert 'wire_validate_owned_bundle(b,target_pk,callsign' in src
cjson=Path(os.environ['IDF_PATH'])/'components/json/cJSON'
pre='''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cert_wire.h"
static char *bundle;
static const char*js(cJSON*j,const char*k){cJSON*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsString(v)?v->valuestring:NULL;}
'''
tail='''
int main(void){
 const char* names[]={"BH1JSS","P-BH1JSS","AI-BH1JSS","WEB-BH1JSS"};
 for(int i=0;i<4;i++){
  char json[160];snprintf(json,sizeof(json),"{\\"userCert\\":{\\"subject\\":{\\"callsign\\":\\"%s\\"}}}",names[i]);bundle=json;
  struct {char call[13];unsigned char guard;} out={.guard=0x55};
  assert(certificate_login_call(out.call));assert(!strcmp(out.call,names[i]));assert(out.guard==0x55);
 }
 bundle=NULL;char out[13];assert(!certificate_login_call(out));
 bundle="{}";assert(!certificate_login_call(out));
 puts("PASS full signed MQTT names preserved without truncation");
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'test.c').write_text(pre+helper+tail)
 subprocess.run(['cc','-Wall','-Wextra','-Werror','-I'+str(main),'-I'+str(cjson),'-I'+str(main.parent/'components/monocypher'),str(p/'test.c'),str(main/'cert_wire.c'),str(cjson/'cJSON.c'),str(main.parent/'components/monocypher/monocypher.c'),str(main.parent/'components/monocypher/monocypher-ed25519.c'),'-lm','-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
for name in ['P-BH1JSS','AI-BH1JSS']:
 subprocess.run([sys.executable,str(root/'tests/test_profile_transition.py'),name],check=True)
