import json,re,shlex,subprocess as sp,pathlib,sys
src=pathlib.Path(sys.argv[1]).resolve()
cmd=next(c['command'] for c in json.load(open('compile_commands.json')) if c['file'].endswith('/ac_gpu_info.c'))
args=shlex.split(cmd)
sp.run(args[:args.index('-MD')]+['-c',str(src),'-o','profile.o','-Wno-missing-prototypes'],check=True)
link=sp.check_output(['ninja','-t','commands','src/gallium/targets/dri/libgallium-26.1.0.so'],text=True).splitlines()[-1]
libs=[x for x in shlex.split(link) if x.endswith(('.a','.so')) and not x.startswith('src/gallium/targets/dri/libgallium') or x.startswith('--sysroot=')]
wrap=['-Wl,--wrap='+s for s in re.findall(r'__wrap_(\w+)\(',src.read_text())]
sp.run(['aarch64-linux-gnu-g++-14','-o','profile','profile.o',*wrap,'-Wl,--start-group',*libs,'-lm','-pthread','-Wl,--end-group'],check=True)
sp.run(['qemu-aarch64','-L','../sys','./profile'],check=True)
