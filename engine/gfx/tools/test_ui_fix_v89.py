#!/usr/bin/env python3
"""V89 integration guards, table bounds and compiled negative tests.
Optional private fixture directory: <key>.orig and <key>.expected pairs.
No game shader fixtures are committed.
"""
from pathlib import Path
import subprocess, tempfile, sys
root=Path(__file__).resolve().parents[1]/"vk_android"
s=(root/"vka_shlib.c").read_text()
assert s.index("w = spv_override(w, &nb)") < s.index("w = v89_ui_fix(w, &nb)")
assert 'memcmp(L->h->game, "01007EF00011E000", 16)' in s
assert '(!manual || !*manual)' in s and 'strcmp(fix, "0")' in s
c=r'''
#include "vka_ui_fix_v89.h"
#include <assert.h>
int main(int argc,char **argv) {
    assert(sizeof v89_rules/sizeof v89_rules[0]==5);
    for(size_t i=0;i<5;i++) {
        const v89_rule *r=&v89_rules[i]; size_t src=0,out=r->in;
        for(size_t j=0;j<r->n;j++) {
            const v89_edit *e=&r->ed[j];
            assert(e->at>=src && e->at+e->remove<=r->in && e->add<=17);
            src=e->at+e->remove; out=out-e->remove+e->add;
        }
        assert(out==r->out);
        size_t n=r->in*4; uint32_t *p=calloc(r->in,4); assert(p);
        p[0]=0x07230203; assert(v89_ui_fix(p,&n)==p && n==r->in*4); free(p);
    }
    if(argc==3) {
        FILE *f=fopen(argv[1],"rb");assert(f); fseek(f,0,SEEK_END);
        size_t n=ftell(f);rewind(f);uint32_t *p=malloc(n);assert(p);
        assert(fread(p,1,n,f)==n);fclose(f);p=v89_ui_fix(p,&n);
        assert(v89_ui_fix(p,&n)==p);f=fopen(argv[2],"wb");assert(f);
        assert(fwrite(p,1,n,f)==n);fclose(f);free(p);
    }
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp); (p/"test.c").write_text(c)
    subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root),str(p/"test.c"),"-o",str(p/"test")],check=True)
    subprocess.run([str(p/"test")],check=True)
    if len(sys.argv)>1:
        fixtures=Path(sys.argv[1])
        for key in ("927c123422ea91e2","87d900168952ea49","11bb9006c60d49d6","21c3455c9a5c4bf9","aa209f57b133e862"):
            subprocess.run([str(p/"test"),str(fixtures/(key+".orig")),str(p/"out")],check=True)
            assert (p/"out").read_bytes()==(fixtures/(key+".expected")).read_bytes()
print("V89 UI fix guards passed")
