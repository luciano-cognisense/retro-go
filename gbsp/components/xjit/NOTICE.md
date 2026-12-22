# Origem e licença

Este componente (`xjit`) e o backend Xtensa do gpSP (`gbsp-libretro/xtensa/`)
foram importados de mitcha972/ESPGBA (https://github.com/mitcha972/espgba),
commit 02be400 (12/12/2026), pastas `pocketgba/components/xjit` e
`pocketgba/components/gpsp-core`.

Licença: GNU GPL versão 2, a mesma do gpSP. O projeto de origem traz o texto em
`pocketgba/COPYING` e `pocketgba/components/gpsp-core/COPYING`; o texto do gpSP
está em `gbsp/components/gbsp-libretro/COPYING`.

O backend se descreve como parte do projeto esp32-emu-turbo. Algumas codificações
de instrução usam como referência `m68k_jit_backend_xtensa.c` do Dragonfruit
(licença MIT, Kevin Fisher), compatível com a GPLv2.

Alterações locais: ver `git log -- gbsp/components/xjit gbsp/components/gbsp-libretro/xtensa`.
