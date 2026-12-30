/* The five, byte for byte. */
	.section .rodata
	.balign 16
	.globl elf_vimod, elf_vimod_end, elf_replay, elf_replay_end, elf_malice, elf_malice_end, elf_shortcuts, elf_shortcuts_end, elf_sliders, elf_sliders_end
elf_vimod:	.incbin "parts/-vimodloader.elf"
elf_vimod_end:
	.balign 16
elf_replay:	.incbin "parts/-mission-replay.elf"
elf_replay_end:
	.balign 16
elf_malice:	.incbin "parts/-malice.elf"
elf_malice_end:
	.balign 16
elf_shortcuts:	.incbin "parts/gta-shortcuts.elf"
elf_shortcuts_end:
	.balign 16
elf_sliders:	.incbin "parts/gta-sliders.elf"
elf_sliders_end:
	.section .rodata
	.globl web_page, web_page_end, web_a, web_a_end, web_b, web_b_end, web_c, web_c_end
web_page:	.incbin "web/page.html"
web_page_end:
web_a:	.incbin "web/a.woff2"
web_a_end:
web_b:	.incbin "web/b.woff2"
web_b_end:
web_c:	.incbin "web/c.woff2"
web_c_end:
	.section .note.GNU-stack,"",@progbits
