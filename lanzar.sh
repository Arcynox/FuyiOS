#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .vm/salida
iso=.vm/salida/FuyiOS.iso
if [[ ! -s "$iso" ]]; then
  (
    cd .vm
    exec 9>compilacion.lock
    if ! flock -n 9 || fuser seed.iso >/dev/null 2>&1; then
      echo "Ya hay una compilación en curso. Consultá make estado."
      exit 1
    fi
    base=debian-13-generic-amd64.qcow2
    if [[ ! -s "$base" || ! -s sums ]]; then
      url=https://cloud.debian.org/images/cloud/trixie/latest
      curl -fLsS --retry 3 "$url/SHA512SUMS" -o sums.tmp
      curl -fL --retry 3 "$url/$base" -o "$base.tmp"
      mv sums.tmp sums
      mv "$base.tmp" "$base"
    fi
    grep 'generic-amd64.qcow2$' sums | sha512sum -c
    disk="build-$(date +%s)-$$.qcow2"
    qemu-img create -f qcow2 -F qcow2 -b debian-13-generic-amd64.qcow2 "$disk" 32G
    echo "instance-id: fuyi-$$" > meta-data
    tar -cf proyecto.tar -C .. config configurar.sh CHANGELOG.md live/native live/sesion.sh live/terminal.sh
    cat > user-data <<'CLOUD'
#!/bin/bash
set -eo pipefail
trap 'echo FIN-$? >/dev/ttyS0; poweroff' EXIT
mkdir /salida /proyecto /semilla
mount -t 9p -o trans=virtio,version=9p2000.L salida /salida
exec > >(tee /salida/build.log /dev/ttyS0) 2>&1
mount -o ro LABEL=cidata /semilla
cd /proyecto
tar xf /semilla/proyecto.tar
export DEBIAN_FRONTEND=noninteractive
apt-get -o Acquire::Retries=3 update
apt-get -y install live-build build-essential libgtk-3-dev libxtst-dev libxi-dev libsqlite3-dev libthunarx-3-dev libjson-c-dev libgstreamer1.0-dev
./configurar.sh
lb build
cp live-image-amd64.hybrid.iso /salida/FuyiOS.part
mv /salida/FuyiOS.part /salida/FuyiOS.iso
sync
CLOUD
    xorriso -as mkisofs -o seed.iso -V cidata -J -r user-data meta-data proyecto.tar
    qemu-system-x86_64 -accel tcg -cpu max -m 4096 -smp 2 -display none -serial file:consola.log \
      -drive file="$disk",if=virtio,format=qcow2 -cdrom seed.iso \
      -virtfs local,path=salida,mount_tag=salida,security_model=none,id=salida \
      -nic user,model=virtio-net-pci -no-reboot
  )
fi
[[ -s "$iso" ]] || { echo "Revisá .vm/consola.log y .vm/salida/build.log"; exit 1; }
exec qemu-system-x86_64 -name FuyiOS -accel tcg -cpu max -m 4096 -smp 2 -boot d -cdrom "$iso" -display gtk -nic user
