VERSION := $(shell cat VERSION)
.DEFAULT_GOAL := probar
.PHONY: iso probar compilar-vm
iso:
	mkdir -p .vm/live
	bash -o pipefail -c "./live/iso.sh 2>&1 | tee .vm/live/iso.log"
ISO := dist/FuyiOS-$(VERSION)-amd64.iso
OVMF ?= /usr/share/OVMF
NATIVO := $(shell xrandr --current 2>/dev/null | awk '/\*/{print $$1; exit}')
ANCHO ?= $(or $(word 1,$(subst x, ,$(NATIVO))),1280)
ALTO ?= $(shell n=$(or $(word 2,$(subst x, ,$(NATIVO))),800); m=$$((n - 96)); if [ $$n -gt 0 ] && [ $$m -ge 640 ]; then echo $$m; else echo $$n; fi)
QEMU := qemu-system-x86_64 -name FuyiOS $(if $(shell test -r /dev/kvm && test -w /dev/kvm && echo yes),-accel kvm -cpu host,-accel tcg -cpu max) -m 4096 -smp 2 -boot d -cdrom $(ISO) -display gtk,zoom-to-fit=off -vga std -global VGA.xres=$(ANCHO) -global VGA.yres=$(ALTO) -global VGA.vgamem_mb=64 -device usb-ehci,id=usb -device usb-tablet,bus=usb.0 -nic user
QEMU += -device intel-hda -device hda-output

$(ISO):
	$(MAKE) iso
probar: $(ISO)
	$(QEMU)
.PHONY: rapido
rapido: $(ISO)
	bash live/rapido.sh "$(ISO)" $(QEMU)
.PHONY: uefi verificar
uefi: $(ISO)
	$(QEMU) -drive if=pflash,format=raw,readonly=on,file=$(OVMF)/OVMF_CODE_4M.fd \
	  -drive if=pflash,format=raw,snapshot=on,file=$(OVMF)/OVMF_VARS_4M.fd
verificar: $(ISO)
	cd dist && sha256sum -c $(notdir $(ISO)).sha256
	xorriso -indev $(ISO) -report_el_torito plain
	bash tests/base-live.sh $(ISO)
.PHONY: nativo
nativo:
	bash live/native/build.sh .vm/live/native
DEMO_NATIVE = FUYI_DEMO=1 FUYI_DATA="$(CURDIR)/config/includes.chroot/usr/local/share/fuyi/" PATH="$(CURDIR)/.vm/live/native/bin:$$PATH"
.PHONY: tienda
tienda: nativo
	/usr/bin/python3 live/catalogo.py .vm/live/tienda
	$(DEMO_NATIVE) FUYI_DATA="$(CURDIR)/.vm/live/tienda/" fuyi-tienda
.PHONY: novedades
novedades: nativo
	$(DEMO_NATIVE) fuyi-novedades
.PHONY: escritorio
escritorio:
	./tools/reference/bin/fuyi-desktop
.PHONY: demo probar estado test publicar
demo: nativo
	$(DEMO_NATIVE) fuyi
compilar-vm:
	./lanzar.sh
estado:
	@ls -lh $(ISO) $(ISO).sha256 2>/dev/null || tail -n 4 .vm/live/iso.log
test:
	cd config/includes.chroot/usr/local/share/fuyi && sha256sum -c fondos.sha256
	bash -n live/iso.sh
	bash -n live/rapido.sh
	for script in live/minimo.sh live/minimo/*.sh live/minimo/purgar tests/base-live.sh; do bash -n "$$script" || exit 1; done
	bash -n live/idioma.sh
	bash -n live/inter.sh
	cc -fsyntax-only live/reloj.c $$(pkg-config --cflags gtk+-3.0)
	cc -fsyntax-only live/barra.c $$(pkg-config --cflags gtk+-3.0 gio-unix-2.0 x11)
	bin=$$(mktemp) && trap 'rm -f "$$bin"' EXIT && cc tests/imagenes.c -o "$$bin" $$(pkg-config --cflags --libs gtk+-3.0 x11 libsoup-3.0 libwebp) && "$$bin"
	bin=$$(mktemp) && trap 'rm -f "$$bin"' EXIT && cc tests/reloj.c -o "$$bin" $$(pkg-config --cflags --libs gtk+-3.0) && "$$bin"
	bin=$$(mktemp) && trap 'rm -f "$$bin"' EXIT && g++ -std=c++17 tests/rounded.cpp -o "$$bin" $$(pkg-config --cflags --libs cairo glib-2.0) && "$$bin"
	bin=$$(mktemp) && trap 'rm -f "$$bin"' EXIT && cc tests/barra.c -o "$$bin" $$(pkg-config --cflags --libs gtk+-3.0 gio-unix-2.0 x11) -l:libwnck-3.so.0 -lm && "$$bin"
	sh -n config/includes.chroot/usr/local/libexec/fuyi-instalar
	sh -n live/sesion.sh
	bash -n lanzar.sh
	sh -n configurar.sh
	grep -Ex '[0-9]+\.[0-9]+\.[0-9]+' VERSION
	grep -F '## $(VERSION) ' CHANGELOG.md
	/usr/bin/python3 tests/actualizaciones.py
	/usr/bin/python3 tests/bienvenida.py
	/usr/bin/python3 tests/instalacion.py
	/usr/bin/python3 pruebas.py
	/usr/bin/python3 tests/fuyiscript.py
publicar: test
	@test "$$(git branch --show-current)" = main && test -z "$$(git status --porcelain)" || { echo "Usá main y confirmá todos los cambios primero"; exit 1; }
	git tag -a v$(VERSION) -m "FuyiOS $(VERSION)"
	git push --atomic origin main refs/tags/v$(VERSION)

.PHONY: iconos
iconos:
	/usr/bin/python3 live/iconos.py

.PHONY: fuyiscript
fuyiscript:
	/usr/bin/python3 live/fuyiscript.py $(ARGS)

.PHONY: logos
logos:
	/usr/bin/python3 live/logos.py

.PHONY: fichas
fichas:
	/usr/bin/python3 live/fichas.py
