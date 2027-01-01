
TOD-GOG.exe:     file format pei-i386


Disassembly of section .text:

00725a70 <.text+0x324a70>:
  725a70:	6a 02                	push   0x2
  725a72:	8b ce                	mov    ecx,esi
  725a74:	e8 77 8e d6 ff       	call   0x48e8f0
  725a79:	83 f8 ff             	cmp    eax,0xffffffff
  725a7c:	0f 84 12 09 00 00    	je     0x726394
  725a82:	83 f8 01             	cmp    eax,0x1
  725a85:	0f 84 26 09 00 00    	je     0x7263b1
  725a8b:	8b 4b 70             	mov    ecx,DWORD PTR [ebx+0x70]
  725a8e:	e8 8d 27 fb ff       	call   0x6d8220
  725a93:	8d 4c 24 18          	lea    ecx,[esp+0x18]
  725a97:	51                   	push   ecx
  725a98:	8b d1                	mov    edx,ecx
  725a9a:	8b 0d b0 ce a3 00    	mov    ecx,DWORD PTR ds:0xa3ceb0
  725aa0:	52                   	push   edx
  725aa1:	89 44 24 20          	mov    DWORD PTR [esp+0x20],eax
  725aa5:	e8 46 eb de ff       	call   0x5145f0
  725aaa:	8b 47 14             	mov    eax,DWORD PTR [edi+0x14]
  725aad:	50                   	push   eax
  725aae:	e8 fd b9 cd ff       	call   0x4014b0
  725ab3:	8b 44 24 1c          	mov    eax,DWORD PTR [esp+0x1c]
  725ab7:	83 c4 04             	add    esp,0x4
  725aba:	8d 4c 24 54          	lea    ecx,[esp+0x54]
  725abe:	89 47 14             	mov    DWORD PTR [edi+0x14],eax
  725ac1:	51                   	push   ecx
  725ac2:	8b 0d 78 b5 a3 00    	mov    ecx,DWORD PTR ds:0xa3b578
  725ac8:	89 44 24 5c          	mov    DWORD PTR [esp+0x5c],eax
  725acc:	c7 44 24 60 00 00 00 	mov    DWORD PTR [esp+0x60],0x0
  725ad3:	00 
  725ad4:	c7 44 24 64 01 00 00 	mov    DWORD PTR [esp+0x64],0x1
  725adb:	00 
  725adc:	e8 cf f5 d5 ff       	call   0x4850b0
  725ae1:	8b 44 24 54          	mov    eax,DWORD PTR [esp+0x54]
  725ae5:	85 c0                	test   eax,eax
  725ae7:	89 44 24 10          	mov    DWORD PTR [esp+0x10],eax
  725aeb:	74 44                	je     0x725b31
  725aed:	f3 0f 10 05 ec 33 9b 	movss  xmm0,DWORD PTR ds:0x9b33ec
  725af4:	00 
  725af5:	8b 0d 78 b5 a3 00    	mov    ecx,DWORD PTR ds:0xa3b578
  725afb:	8d 54 24 54          	lea    edx,[esp+0x54]
  725aff:	52                   	push   edx
  725b00:	f3 0f 11 44 24 5c    	movss  DWORD PTR [esp+0x5c],xmm0
  725b06:	f3 0f 11 44 24 60    	movss  DWORD PTR [esp+0x60],xmm0
  725b0c:	e8 1f f6 d5 ff       	call   0x485130
  725b11:	8b 44 24 54          	mov    eax,DWORD PTR [esp+0x54]
  725b15:	8d 4c 24 18          	lea    ecx,[esp+0x18]
  725b19:	51                   	push   ecx
  725b1a:	8b 0d 78 b5 a3 00    	mov    ecx,DWORD PTR ds:0xa3b578
  725b20:	89 44 24 14          	mov    DWORD PTR [esp+0x14],eax
  725b24:	e8 c7 f5 d5 ff       	call   0x4850f0
  725b29:	8b 54 24 18          	mov    edx,DWORD PTR [esp+0x18]
  725b2d:	89 54 24 10          	mov    DWORD PTR [esp+0x10],edx
  725b31:	8b cd                	mov    ecx,ebp
  725b33:	e8                   	.byte 0xe8
  725b34:	38                   	.byte 0x38
