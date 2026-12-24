t_random_town::preplacement(t_adventure_map &, int)  @ 0x7f53a0, 685 B]
eax=fs:[0x0]; >-0x1; >offset __ehhandler$t_random_town::preplacement(t_adventure_map &, int); >eax; eax=[esp+0x14]; fs:[0x0]=esp; sub esp,0x14; test eax,eax; >ebx; >esi; ebx=ecx; jne 281
esi=[esp+0x2c]; >0x0; >esi; lea ecx,[ebx+0x120]; call t_linkage_data::get_link_alignment(t_adventure_map &, int) const
cmp eax,0x6; je 4f
cmp eax,0x7; je 4f
>eax; call t_linkage_data::link_alignment_to_town_type(t_linkage_data::t_link_alignment)
add esp,0x4; jmp ce
4f:; eax=[ebx+0x40]; ecx=[eax+0x4]; edx=[ecx+ebx+0x40]; lea ecx,[ecx+ebx+0x40]; call [edx+0x34]
cmp eax,0x6; jne 9e
eax=[random]; lea ecx,[eax+2*eax]; lea edx,[eax+4*ecx]; ecx=0x6; shl edx,0x4; add edx,eax; shl edx,0x8; sub edx,eax; lea eax,[eax+4*edx+0x269ec3]; [random]=eax; sar eax,0x10; and eax,0x7fff; cdq; idiv ecx; [ebx+0x118]=edx
jmp d4
9e:; edx=[ebx+0x40]; eax=[edx+0x4]; edx=[eax+ebx+0x40]; lea ecx,[eax+ebx+0x40]; call [edx+0x34]
>eax; ecx=esi; call t_adventure_map::get_player_number(t_player_color) const
esi=[esi+0x640]; eax=[esi+4*eax]; test eax,eax; je c9
add eax,-0x4; jmp cb
c9:; xor eax,eax
cb:; eax=[eax+0x64]
ce:; [ebx+0x118]=eax
d4:; eax=[ebx+0x40]; >ebp; lea ebp,[ebx+0x40]; >edi; ecx=[eax+0x8]; lea esi,[ecx+ebx+0x40]; ecx=ebx; call t_stationary_adventure_object::get_major_subtype() const
edx=[esi]; >eax; ecx=esi; call [edx+0x14]
>eax; eax=[ebx+0x118]; >eax; call get_town_model_name(t_town_type, t_town_image_level, t_two_way_facing)
cl=B[esp+0x40]; add esp,0xc; B[esp+0x14]=cl; lea ecx,[esp+0x14]; >0x0; esi=eax; call TIDY
edi=esi; xor eax,eax; >0x1; edi=ecx; lea ecx,[esp+0x18]; >edi; [esp+0x18]=edi; GROWCOPY lea ecx,[esp+0x14]; xor esi,esi; >ecx; ecx=ebp; [esp+0x30]=esi; call t_abstract_stationary_adv_object::set_model(string const &)
or edi,-0x1; >0x1; lea ecx,[esp+0x18]; [esp+0x30]=edi; call TIDY
>0x1ac; call ??2@YAPAXI@Z
add esp,0x4; [esp+0x10]=eax; cmp eax,esi; [esp+0x2c]=0x1; je 1a6
>0x1; >ebx; ecx=eax; call t_town::t_town(t_abstract_town *)
esi=eax
1a6:; test esi,esi; [esp+0x2c]=edi; je 1b1
inc [esi+0x4]
1b1:; ecx=[ebx+0x14c]; call t_counted_object::remove_reference() const
[ebx+0x14c]=esi; esi=[esp+0x34]; ecx=[ebx+0x14c]; >esi; >offset k_all_spells; >offset k_no_spells; call t_town::create_spells(bitset<188> const &, bitset<188> const &, t_adventure_map &)
al=B[ebx+0x11c]; test al,al; jne 1f1
ecx=[ebx+0x14c]; call t_town::set_start_buildings()
1f1:; al=B[ebx+0x11d]; test al,al; jne 206
ecx=[ebx+0x14c]; call t_town::set_start_creatures()
206:; ecx=[ebx+0x14c]; call t_town::set_start_population()
al=B[ebx+0x11e]; test al,al; jne 24e
lea ecx,[ebx+0x140]; edx=0x2; eax=ecx
228:; [eax]=edi; sub eax,0x4; dec edx; jne 228
eax=[ecx]; and eax,0xf; [ecx]=eax; lea eax,[ebx+0x148]; ecx=0x2
242:; [eax]=0x0; sub eax,0x4; dec ecx; jne 242
24e:; edx=[esi+0x48]; eax=[esi+0x44]; ecx=[ebx+0x148]; >edx; edx=[ebx+0x144]; >eax; eax=[ebx+0x140]; >ecx; ecx=[ebx+0x13c]; >edx; >eax; >ecx; ecx=[ebx+0x14c]; call t_town::setup_school_skills(t_skill_set, t_skill_set, t_skill_set)
pop edi; pop ebp; jmp 285
281:; esi=[esp+0x2c]
285:; ebx=[ebx+0x14c]; eax=[esp+0x30]; >eax; >esi; edx=[ebx]; ecx=ebx; call [edx+0x74]
ecx=[esp+0x1c]; pop esi; pop ebx; fs:[0x0]=ecx; add esp,0x20; ret 0x8
