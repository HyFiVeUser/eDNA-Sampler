import subprocess
from os.path import join

Import("env")

def get_firmware_specifier_build_flag():    
    ret = subprocess.run(["git", "describe", "--dirty"], stdout=subprocess.PIPE, text=True) #Uses only annotated tags
    #ret = subprocess.run(["git", "describe", "--dirty", "--tags"], stdout=subprocess.PIPE, text=True) #Uses any tags
    build_version = ret.stdout.strip()
    build_flag = "\"" + build_version + "\""
    print ("Firmware Revision: " + build_version)
    return (build_flag)

def generate_version_file(build_flag, project_dir):
    version_file_path = join(project_dir, 'include', 'version.h')
    with open(version_file_path, 'w') as f:
        f.write(f'#define FIRMWARE_VERSION {build_flag}\n')

build_flag = get_firmware_specifier_build_flag()
project_dir = env.subst("$PROJECT_DIR")
generate_version_file(build_flag, project_dir)
