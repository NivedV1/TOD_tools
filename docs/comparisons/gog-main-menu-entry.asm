
TOD-GOG.exe:     file format pei-i386


Disassembly of section .text:

00704d10 <.text+0x303d10>:
  704d10:	83 ec 2c             	sub    esp,0x2c
  704d13:	56                   	push   esi
  704d14:	57                   	push   edi
  704d15:	8b 3d 5c b7 a3 00    	mov    edi,DWORD PTR ds:0xa3b75c
  704d1b:	33 f6                	xor    esi,esi
  704d1d:	8d 4c 24 08          	lea    ecx,[esp+0x8]
  704d21:	89 74 24 08          	mov    DWORD PTR [esp+0x8],esi
  704d25:	8b 47 18             	mov    eax,DWORD PTR [edi+0x18]
  704d28:	51                   	push   ecx
  704d29:	8b 0d c8 bb a3 00    	mov    ecx,DWORD PTR ds:0xa3bbc8
  704d2f:	89 44 24 1c          	mov    DWORD PTR [esp+0x1c],eax
  704d33:	e8 38 61 17 00       	call   0x87ae70
  704d38:	8b 4f 40             	mov    ecx,DWORD PTR [edi+0x40]
  704d3b:	56                   	push   esi
  704d3c:	68 64 04 00 00       	push   0x464
  704d41:	e8 fa 55 16 00       	call   0x86a340
  704d46:	8b 54 24 38          	mov    edx,DWORD PTR [esp+0x38]
  704d4a:	39 72 3c             	cmp    DWORD PTR [edx+0x3c],esi
  704d4d:	0f 85 72 06 00 00    	jne    0x7053c5
  704d53:	53                   	push   ebx
  704d54:	8b 5f 40             	mov    ebx,DWORD PTR [edi+0x40]
  704d57:	55                   	push   ebp
  704d58:	8d 44 24 14          	lea    eax,[esp+0x14]
  704d5c:	50                   	push   eax
  704d5d:	6a 7f                	push   0x7f
  704d5f:	8b cb                	mov    ecx,ebx
  704d61:	e8 1a 51 16 00       	call   0x869e80
  704d66:	6a 7f                	push   0x7f
  704d68:	8b cb                	mov    ecx,ebx
  704d6a:	e8 41 67 16 00       	call   0x86b4b0
  704d6f:	8b 4c 24 14          	mov    ecx,DWORD PTR [esp+0x14]
  704d73:	89 4c 24 1c          	mov    DWORD PTR [esp+0x1c],ecx
  704d77:	8b 0d 60 b8 a3 00    	mov    ecx,DWORD PTR ds:0xa3b860
  704d7d:	8b 11                	mov    edx,DWORD PTR [ecx]
  704d7f:	8d 44 24 1c          	lea    eax,[esp+0x1c]
  704d83:	50                   	push   eax
  704d84:	6a 03                	push   0x3
  704d86:	ff 52 44             	call   DWORD PTR [edx+0x44]
  704d89:	8b 4c 24 10          	mov    ecx,DWORD PTR [esp+0x10]
  704d8d:	89 31                	mov    DWORD PTR [ecx],esi
  704d8f:	8b 54 24 10          	mov    edx,DWORD PTR [esp+0x10]
  704d93:	89 72 04             	mov    DWORD PTR [edx+0x4],esi
  704d96:	8b 44 24 10          	mov    eax,DWORD PTR [esp+0x10]
  704d9a:	8d 4c 24 18          	lea    ecx,[esp+0x18]
  704d9e:	51                   	push   ecx
  704d9f:	89 70 08             	mov    DWORD PTR [eax+0x8],esi
  704da2:	8b 4f 40             	mov    ecx,DWORD PTR [edi+0x40]
  704da5:	68 d6 00 00 00       	push   0xd6
  704daa:	e8 d1 50 16 00       	call   0x869e80
  704daf:	8b 54 24 10          	mov    edx,DWORD PTR [esp+0x10]
  704db3:	8b 44 24 18          	mov    eax,DWORD PTR [esp+0x18]
  704db7:	89 42 0c             	mov    DWORD PTR [edx+0xc],eax
  704dba:	8b 4c 24 10          	mov    ecx,DWORD PTR [esp+0x10]
  704dbe:	c7 41 10 0d 00 00 00 	mov    DWORD PTR [ecx+0x10],0xd
  704dc5:	8b 54 24 10          	mov    edx,DWORD PTR [esp+0x10]
  704dc9:	89 72 14             	mov    DWORD PTR [edx+0x14],esi
  704dcc:	8b 44 24 10          	mov    eax,DWORD PTR [esp+0x10]
  704dd0:	89 70 18             	mov    DWORD PTR [eax+0x18],esi
  704dd3:	8b 4c 24 10          	mov    ecx,DWORD PTR [esp+0x10]
  704dd7:	89 71 1c             	mov    DWORD PTR [ecx+0x1c],esi
  704dda:	8b 54 24 10          	mov    edx,DWORD PTR [esp+0x10]
  704dde:	bb 01 00 00 00       	mov    ebx,0x1
  704de3:	8d 44 24 14          	lea    eax,[esp+0x14]
  704de7:	89 5a 20             	mov    DWORD PTR [edx+0x20],ebx
  704dea:	8b 6f 40             	mov    ebp,DWORD PTR [edi+0x40]
  704ded:	50                   	push   eax
  704dee:	6a 7f                	push   0x7f
