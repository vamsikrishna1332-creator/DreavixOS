.code16
.section .text
.global _start
_start:
 cli
 xor %ax,%ax
 mov %ax,%ds
 mov %ax,%ss
 mov $0x7c00,%sp
 mov %dl,boot_drive
 mov $66,%al
 out %al,$0xe9
 # read a fixed, contiguous 56 KiB kernel from sectors 2..113 via INT 13 extensions
 mov $0x42,%ah
 mov boot_drive,%dl
 mov $dap,%si
 int $0x13
 jc disk_error
 mov $68,%al
 out %al,$0xe9
 # query VESA mode 0x118 (1024x768x32) into 0x8000
 mov $0x4f01,%ax
 mov $0x0118,%cx
 mov $0x0800,%bx
 mov %bx,%es
 xor %di,%di
 int $0x10
 cmp $0x004f,%ax
 jne vga_fallback
 # save framebuffer addr/pitch/res to 0x7000 (after BIOS info)
 mov $0x7000,%di
 mov $0x0800,%bx
 mov %bx,%es
 mov %es:0x28,%eax
 mov %eax,0x7000
 mov %es:0x10,%ax
 mov %ax,0x7004
 mov %es:0x12,%ax
 mov %ax,0x7006
 mov %es:0x14,%ax
 mov %ax,0x7008
 mov %es:0x19,%al
 mov %al,0x700a
 mov $0x4f02,%ax
 mov $0x4118,%bx
 int $0x10
 cmp $0x004f,%ax
 jne vga_fallback
 mov $86,%al
 out %al,$0xe9
 jmp enter_pm
vga_fallback:
 mov $0x13,%ax
 int $0x10
 movl $0xa0000,0x7000
 movw $320,0x7004
 movw $320,0x7006
 movw $200,0x7008
 movb $8,0x700a
enter_pm:
 mov $80,%al
 out %al,$0xe9
 cli
 lgdt gdt_descriptor
 mov %cr0,%eax
 or $1,%eax
 mov %eax,%cr0
 ljmp $0x08,$protected
.code32
protected:
 mov $0x10,%ax
 mov %ax,%ds
 mov %ax,%es
 mov %ax,%ss
 mov $0x90000,%esp
 mov $0x7000,%eax
 push %eax
 mov $0x10000,%eax
 call *%eax
halt: hlt
 jmp halt
.code16
disk_error:
 mov $69,%al
 out %al,$0xe9
 mov $0xe0,%al
 out %al,$0x80
 jmp disk_error
.align 8
gdt:
 .quad 0
 .word 0xffff,0x0000,0x9a00,0x00cf
 .word 0xffff,0x0000,0x9200,0x00cf
gdt_end:
gdt_descriptor:
 .word gdt_end-gdt-1
 .long gdt
.align 4
dap:
 .byte 0x10,0
 .word 112
 .word 0x0000,0x1000
 .quad 1
boot_drive: .byte 0
.org 510
.word 0xaa55
