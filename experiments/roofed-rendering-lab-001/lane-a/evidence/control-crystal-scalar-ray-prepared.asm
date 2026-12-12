400da520 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const>:
400da520:	018136        	entry	a1, 192
400da523:	d70e81        	l32r	a8, 400d015c <_stext+0x13c>
400da526:	fa0650        	wfr	f0, a6
400da529:	fa3850        	wfr	f3, a8
400da52c:	fa7c      	movi.n	a10, -1
400da52e:	6b0300        	ole.s	b0, f3, f0
400da531:	1b0c      	movi.n	a11, 1
400da533:	166152        	s32i	a5, a1, 88
400da536:	0a5d      	mov.n	a5, a10
400da538:	d35b00        	movt	a5, a11, b0
400da53b:	136152        	s32i	a5, a1, 76
400da53e:	162152        	l32i	a5, a1, 88
400da541:	186172        	s32i	a7, a1, 96
400da544:	146142        	s32i	a4, a1, 80
400da547:	180113        	lsi	f1, a1, 96
400da54a:	1b6122        	s32i	a2, a1, 108
400da54d:	2528      	l32i.n	a2, a5, 8
400da54f:	142192        	l32i	a9, a1, 80
400da552:	6b0310        	ole.s	b0, f3, f1
400da555:	1a6122        	s32i	a2, a1, 104
400da558:	000513        	lsi	f1, a5, 0
400da55b:	d7fd21        	l32r	a2, 400d0550 <_stext+0x530>
400da55e:	0488      	l32i.n	a8, a4, 0
400da560:	2978      	l32i.n	a7, a9, 8
400da562:	1448      	l32i.n	a4, a4, 4
400da564:	8ca092        	movi	a9, 140
400da567:	d3ab00        	movt	a10, a11, b0
400da56a:	176162        	s32i	a6, a1, 92
400da56d:	fa0010        	abs.s	f0, f0
400da570:	619a      	add.n	a6, a1, a9
400da572:	194113        	ssi	f1, a1, 100
400da575:	090c      	movi.n	a9, 0
400da577:	fa1250        	wfr	f1, a2
400da57a:	0699      	s32i.n	a9, a6, 0
400da57c:	1699      	s32i.n	a9, a6, 4
400da57e:	045692        	s16i	a9, a6, 8
400da581:	034633        	ssi	f3, a6, 12
400da584:	085692        	s16i	a9, a6, 16
400da587:	1c6182        	s32i	a8, a1, 112
400da58a:	1d6142        	s32i	a4, a1, 116
400da58d:	1e6172        	s32i	a7, a1, 120
400da590:	1061a2        	s32i	a10, a1, 64
400da593:	4b0010        	olt.s	b0, f0, f1
400da596:	010523        	lsi	f2, a5, 4
400da599:	020076        	bf	b0, 400da59f <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x7f>
400da59c:	005106        	j	400da6e4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1c4>
400da59f:	d6f0a1        	l32r	a10, 400d0160 <_stext+0x140>
400da5a2:	1721b2        	l32i	a11, a1, 92
400da5a5:	d189      	s32i.n	a8, a1, 52
400da5a7:	0b4123        	ssi	f2, a1, 44
400da5aa:	0e4133        	ssi	f3, a1, 56
400da5ad:	3300a5        	call8	4010d5b8 <__divsf3>
400da5b0:	fa0a50        	wfr	f0, a10
400da5b3:	0e0133        	lsi	f3, a1, 56
400da5b6:	170113        	lsi	f1, a1, 92
400da5b9:	fa0010        	abs.s	f0, f0
400da5bc:	154103        	ssi	f0, a1, 84
400da5bf:	4b0310        	olt.s	b0, f3, f1
400da5c2:	d188      	l32i.n	a8, a1, 52
400da5c4:	0b0123        	lsi	f2, a1, 44
400da5c7:	142192        	l32i	a9, a1, 80
400da5ca:	021076        	bt	b0, 400da5d0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xb0>
400da5cd:	00b9c6        	j	400da8b8 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x398>
400da5d0:	060913        	lsi	f1, a9, 24
400da5d3:	150103        	lsi	f0, a1, 84
400da5d6:	180143        	lsi	f4, a1, 96
400da5d9:	d7dd21        	l32r	a2, 400d0550 <_stext+0x530>
400da5dc:	2a1100        	mul.s	f1, f1, f0
400da5df:	fa0410        	abs.s	f0, f4
400da5e2:	fa4250        	wfr	f4, a2
400da5e5:	4b0040        	olt.s	b0, f0, f4
400da5e8:	021076        	bt	b0, 400da5ee <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xce>
400da5eb:	0044c6        	j	400da702 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1e2>
400da5ee:	142192        	l32i	a9, a1, 80
400da5f1:	d7d821        	l32r	a2, 400d0554 <_stext+0x534>
400da5f4:	240952        	l8ui	a5, a9, 36
400da5f7:	116122        	s32i	a2, a1, 68
400da5fa:	fa0250        	wfr	f0, a2
400da5fd:	14a556        	bnez	a5, 400da74b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x22b>
400da600:	102122        	l32i	a2, a1, 64
400da603:	1157d0        	slli	a5, a7, 3
400da606:	757a      	add.n	a7, a5, a7
400da608:	1152d0        	slli	a5, a2, 3
400da60b:	552a      	add.n	a5, a5, a2
400da60d:	1177c0        	slli	a7, a7, 4
400da610:	278a      	add.n	a2, a7, a8
400da612:	1155c0        	slli	a5, a5, 4
400da615:	126152        	s32i	a5, a1, 72
400da618:	140c      	movi.n	a4, 1
400da61a:	025d      	mov.n	a5, a2
400da61c:	032d      	mov.n	a2, a3
400da61e:	001d86        	j	400da698 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x178>
400da621:	4b0200        	olt.s	b0, f2, f0
400da624:	021076        	bt	b0, 400da62a <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x10a>
400da627:	005486        	j	400da77d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x25d>
400da62a:	300133        	lsi	f3, a1, 192
400da62d:	4b0320        	olt.s	b0, f3, f2
400da630:	020076        	bf	b0, 400da636 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x116>
400da633:	009a86        	j	400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da636:	1d2172        	l32i	a7, a1, 116
400da639:	1a2132        	l32i	a3, a1, 104
400da63c:	190143        	lsi	f4, a1, 100
400da63f:	737a      	add.n	a7, a3, a7
400da641:	bb0c      	movi.n	a11, 11
400da643:	1d6172        	s32i	a7, a1, 116
400da646:	0a3240        	add.s	f3, f2, f4
400da649:	1a0c      	movi.n	a10, 1
400da64b:	01bb77        	bgeu	a11, a7, 400da650 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x130>
400da64e:	0a0c      	movi.n	a10, 0
400da650:	0f4123        	ssi	f2, a1, 60
400da653:	74a0a0        	extui	a10, a10, 0, 8
400da656:	fa2300        	mov.s	f2, f3
400da659:	170c      	movi.n	a7, 1
400da65b:	034642        	s8i	a4, a6, 3
400da65e:	23fa16        	beqz	a10, 400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da661:	11a5f0        	slli	a10, a5, 1
400da664:	a2aa      	add.n	a10, a2, a10
400da666:	1d2132        	l32i	a3, a1, 116
400da669:	011aa2        	l16ui	a10, a10, 2
400da66c:	1d5a37        	bbc	a10, a3, 400da68d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x16d>
400da66f:	03cd      	mov.n	a12, a3
400da671:	05bd      	mov.n	a11, a5
400da673:	02ad      	mov.n	a10, a2
400da675:	0e4103        	ssi	f0, a1, 56
400da678:	0c4113        	ssi	f1, a1, 48
400da67b:	0b4123        	ssi	f2, a1, 44
400da67e:	fd6765        	call8	400d7cf4 <_ZNK8tangents6cavern6Cavern14columnMaterialEji$part$8>
400da681:	0e0103        	lsi	f0, a1, 56
400da684:	0c0113        	lsi	f1, a1, 48
400da687:	0b0123        	lsi	f2, a1, 44
400da68a:	12aa56        	bnez	a10, 400da7b8 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x298>
400da68d:	441b      	addi.n	a4, a4, 1
400da68f:	e1a072        	movi	a7, 225
400da692:	029477        	bne	a4, a7, 400da698 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x178>
400da695:	008206        	j	400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da698:	4b0120        	olt.s	b0, f1, f2
400da69b:	021076        	bt	b0, 400da6a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x181>
400da69e:	ffdfc6        	j	400da621 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x101>
400da6a1:	4b0100        	olt.s	b0, f1, f0
400da6a4:	021076        	bt	b0, 400da6aa <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x18a>
400da6a7:	003486        	j	400da77d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x25d>
400da6aa:	300133        	lsi	f3, a1, 192
400da6ad:	4b0310        	olt.s	b0, f3, f1
400da6b0:	020076        	bf	b0, 400da6b6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x196>
400da6b3:	007a86        	j	400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da6b6:	1c2172        	l32i	a7, a1, 112
400da6b9:	132182        	l32i	a8, a1, 76
400da6bc:	150143        	lsi	f4, a1, 84
400da6bf:	787a      	add.n	a7, a8, a7
400da6c1:	8fa0b2        	movi	a11, 143
400da6c4:	1c6172        	s32i	a7, a1, 112
400da6c7:	558a      	add.n	a5, a5, a8
400da6c9:	0a3140        	add.s	f3, f1, f4
400da6cc:	1a0c      	movi.n	a10, 1
400da6ce:	02bb77        	bgeu	a11, a7, 400da6d4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1b4>
400da6d1:	00a0a2        	movi	a10, 0
400da6d4:	0f4113        	ssi	f1, a1, 60
400da6d7:	74a0a0        	extui	a10, a10, 0, 8
400da6da:	fa1300        	mov.s	f1, f3
400da6dd:	070c      	movi.n	a7, 0
400da6df:	ffde06        	j	400da65b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x13b>
400da6e2:	00          	.byte 00
400da6e3:	00          	.byte 00
400da6e4:	d79c21        	l32r	a2, 400d0554 <_stext+0x534>
400da6e7:	180143        	lsi	f4, a1, 96
400da6ea:	fa1250        	wfr	f1, a2
400da6ed:	156122        	s32i	a2, a1, 84
400da6f0:	d79821        	l32r	a2, 400d0550 <_stext+0x530>
400da6f3:	fa0410        	abs.s	f0, f4
400da6f6:	fa4250        	wfr	f4, a2
400da6f9:	4b0040        	olt.s	b0, f0, f4
400da6fc:	020076        	bf	b0, 400da702 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1e2>
400da6ff:	ffbac6        	j	400da5ee <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xce>
400da702:	d697a1        	l32r	a10, 400d0160 <_stext+0x140>
400da705:	1821b2        	l32i	a11, a1, 96
400da708:	d189      	s32i.n	a8, a1, 52
400da70a:	0c4113        	ssi	f1, a1, 48
400da70d:	0b4123        	ssi	f2, a1, 44
400da710:	0e4133        	ssi	f3, a1, 56
400da713:	32ea65        	call8	4010d5b8 <__divsf3>
400da716:	fa0a50        	wfr	f0, a10
400da719:	0e0133        	lsi	f3, a1, 56
400da71c:	180143        	lsi	f4, a1, 96
400da71f:	fa0010        	abs.s	f0, f0
400da722:	114103        	ssi	f0, a1, 68
400da725:	4b0340        	olt.s	b0, f3, f4
400da728:	d188      	l32i.n	a8, a1, 52
400da72a:	0c0113        	lsi	f1, a1, 48
400da72d:	0b0123        	lsi	f2, a1, 44
400da730:	142192        	l32i	a9, a1, 80
400da733:	021076        	bt	b0, 400da739 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x219>
400da736:	006186        	j	400da8c0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3a0>
400da739:	080903        	lsi	f0, a9, 32
400da73c:	142192        	l32i	a9, a1, 80
400da73f:	110143        	lsi	f4, a1, 68
400da742:	240952        	l8ui	a5, a9, 36
400da745:	2a0040        	mul.s	f0, f0, f4
400da748:	eb4516        	beqz	a5, 400da600 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xe0>
400da74b:	312122        	l32i	a2, a1, 196
400da74e:	00a216        	beqz	a2, 400da75c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x23c>
400da751:	940b      	addi.n	a9, a4, -1
400da753:	0579f6        	bgeui	a9, 7, 400da75c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x23c>
400da756:	023566        	bnei	a5, 3, 400da75c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x23c>
400da759:	005ac6        	j	400da8c8 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3a8>
400da75c:	1b21a2        	l32i	a10, a1, 108
400da75f:	120c      	movi.n	a2, 1
400da761:	4c1c      	movi.n	a12, 20
400da763:	20b660        	or	a11, a6, a6
400da766:	004622        	s8i	a2, a6, 0
400da769:	014652        	s8i	a5, a6, 1
400da76c:	025682        	s16i	a8, a6, 4
400da76f:	035642        	s16i	a4, a6, 6
400da772:	045672        	s16i	a7, a6, 8
400da775:	abc0a5        	call8	40086380 <memcpy>
400da778:	1b2122        	l32i	a2, a1, 108
400da77b:	f01d      	retw.n
400da77d:	300133        	lsi	f3, a1, 192
400da780:	4b0300        	olt.s	b0, f3, f0
400da783:	020076        	bf	b0, 400da789 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x269>
400da786:	0045c6        	j	400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da789:	1e2172        	l32i	a7, a1, 120
400da78c:	102182        	l32i	a8, a1, 64
400da78f:	122132        	l32i	a3, a1, 72
400da792:	787a      	add.n	a7, a8, a7
400da794:	110143        	lsi	f4, a1, 68
400da797:	553a      	add.n	a5, a5, a3
400da799:	1e6172        	s32i	a7, a1, 120
400da79c:	b31c      	movi.n	a3, 27
400da79e:	0a3400        	add.s	f3, f4, f0
400da7a1:	1a0c      	movi.n	a10, 1
400da7a3:	01b377        	bgeu	a3, a7, 400da7a8 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x288>
400da7a6:	0a0c      	movi.n	a10, 0
400da7a8:	0f4103        	ssi	f0, a1, 60
400da7ab:	74a0a0        	extui	a10, a10, 0, 8
400da7ae:	fa0300        	mov.s	f0, f3
400da7b1:	270c      	movi.n	a7, 2
400da7b3:	ffa906        	j	400da65b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x13b>
400da7b6:	00          	.byte 00
400da7b7:	00          	.byte 00
400da7b8:	312182        	l32i	a8, a1, 196
400da7bb:	024672        	s8i	a7, a6, 2
400da7be:	0c0816        	beqz	a8, 400da882 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x362>
400da7c1:	023a26        	beqi	a10, 3, 400da7c7 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2a7>
400da7c4:	002e86        	j	400da882 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x362>
400da7c7:	317f30        	srai	a7, a3, 31
400da7ca:	c07730        	sub	a7, a7, a3
400da7cd:	0b17d6        	bgez	a7, 400da882 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x362>
400da7d0:	0283a6        	blti	a3, 8, 400da7d6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2b6>
400da7d3:	003686        	j	400da8b1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x391>
400da7d6:	142192        	l32i	a9, a1, 80
400da7d9:	162182        	l32i	a8, a1, 88
400da7dc:	2978      	l32i.n	a7, a9, 8
400da7de:	050933        	lsi	f3, a9, 20
400da7e1:	ca7700        	float.s	f7, a7, 0
400da7e4:	09b8      	l32i.n	a11, a9, 0
400da7e6:	19a8      	l32i.n	a10, a9, 4
400da7e8:	030983        	lsi	f8, a9, 12
400da7eb:	040943        	lsi	f4, a9, 16
400da7ee:	ca5b00        	float.s	f5, a11, 0
400da7f1:	ca6a00        	float.s	f6, a10, 0
400da7f4:	0a7730        	add.s	f7, f7, f3
400da7f7:	300133        	lsi	f3, a1, 192
400da7fa:	80a032        	movi	a3, 128
400da7fd:	0a5580        	add.s	f5, f5, f8
400da800:	0a6640        	add.s	f6, f6, f4
400da803:	224133        	ssi	f3, a1, 136
400da806:	030883        	lsi	f8, a8, 12
400da809:	1f4113        	ssi	f1, a1, 124
400da80c:	204123        	ssi	f2, a1, 128
400da80f:	214103        	ssi	f0, a1, 132
400da812:	fa4100        	mov.s	f4, f1
400da815:	fa3200        	mov.s	f3, f2
400da818:	713a      	add.n	a7, a1, a3
400da81a:	000086        	j	400da820 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x300>
400da81d:	000733        	lsi	f3, a7, 0
400da820:	4b0340        	olt.s	b0, f3, f4
400da823:	020076        	bf	b0, 400da829 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x309>
400da826:	000743        	lsi	f4, a7, 0
400da829:	04c772        	addi	a7, a7, 4
400da82c:	ed9767        	bne	a7, a6, 400da81d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2fd>
400da82f:	0f0133        	lsi	f3, a1, 60
400da832:	322132        	l32i	a3, a1, 200
400da835:	312182        	l32i	a8, a1, 196
400da838:	054143        	ssi	f4, a1, 20
400da83b:	044133        	ssi	f3, a1, 16
400da83e:	180143        	lsi	f4, a1, 96
400da841:	170133        	lsi	f3, a1, 92
400da844:	076132        	s32i	a3, a1, 28
400da847:	066182        	s32i	a8, a1, 24
400da84a:	034143        	ssi	f4, a1, 12
400da84d:	024183        	ssi	f8, a1, 8
400da850:	014133        	ssi	f3, a1, 4
400da853:	004173        	ssi	f7, a1, 0
400da856:	faf640        	rfr	a15, f6
400da859:	fae540        	rfr	a14, f5
400da85c:	3d0c      	movi.n	a13, 3
400da85e:	70c1c2        	addi	a12, a1, 112
400da861:	06bd      	mov.n	a11, a6
400da863:	02ad      	mov.n	a10, a2
400da865:	0e4103        	ssi	f0, a1, 56
400da868:	0c4113        	ssi	f1, a1, 48
400da86b:	0b4123        	ssi	f2, a1, 44
400da86e:	fdc3e5        	call8	400d84ac <tangents::cavern::Cavern::shapedRay(tangents::cavern::Cavern::RayHit&, int const*, unsigned char, float, float, float, float, float, float, float, float, unsigned int, unsigned int&) const>
400da871:	0e0103        	lsi	f0, a1, 56
400da874:	0c0113        	lsi	f1, a1, 48
400da877:	0b0123        	lsi	f2, a1, 44
400da87a:	3aec      	bnez.n	a10, 400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da87c:	0246a2        	s8i	a10, a6, 2
400da87f:	ff8286        	j	400da68d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x16d>
400da882:	035d      	mov.n	a5, a3
400da884:	1c2132        	l32i	a3, a1, 112
400da887:	1e2122        	l32i	a2, a1, 120
400da88a:	0f0103        	lsi	f0, a1, 60
400da88d:	140c      	movi.n	a4, 1
400da88f:	004642        	s8i	a4, a6, 0
400da892:	0146a2        	s8i	a10, a6, 1
400da895:	025632        	s16i	a3, a6, 4
400da898:	035652        	s16i	a5, a6, 6
400da89b:	045622        	s16i	a2, a6, 8
400da89e:	034603        	ssi	f0, a6, 12
400da8a1:	1b21a2        	l32i	a10, a1, 108
400da8a4:	4c1c      	movi.n	a12, 20
400da8a6:	20b660        	or	a11, a6, a6
400da8a9:	abad65        	call8	40086380 <memcpy>
400da8ac:	1b2122        	l32i	a2, a1, 108
400da8af:	f01d      	retw.n
400da8b1:	035d      	mov.n	a5, a3
400da8b3:	3a0c      	movi.n	a10, 3
400da8b5:	fff2c6        	j	400da884 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x364>
400da8b8:	030913        	lsi	f1, a9, 12
400da8bb:	ff4506        	j	400da5d3 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xb3>
400da8be:	00          	.byte 00
400da8bf:	00          	.byte 00
400da8c0:	050903        	lsi	f0, a9, 20
400da8c3:	ff9d46        	j	400da73c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x21c>
400da8c6:	00          	.byte 00
400da8c7:	00          	.byte 00
400da8c8:	142192        	l32i	a9, a1, 80
400da8cb:	ca7700        	float.s	f7, a7, 0
400da8ce:	050943        	lsi	f4, a9, 20
400da8d1:	030993        	lsi	f9, a9, 12
400da8d4:	ca8400        	float.s	f8, a4, 0
400da8d7:	040953        	lsi	f5, a9, 16
400da8da:	ca6800        	float.s	f6, a8, 0
400da8dd:	0a7740        	add.s	f7, f7, f4
400da8e0:	162142        	l32i	a4, a1, 88
400da8e3:	300143        	lsi	f4, a1, 192
400da8e6:	80a022        	movi	a2, 128
400da8e9:	0a6690        	add.s	f6, f6, f9
400da8ec:	0a8850        	add.s	f8, f8, f5
400da8ef:	224143        	ssi	f4, a1, 136
400da8f2:	030493        	lsi	f9, a4, 12
400da8f5:	1f4113        	ssi	f1, a1, 124
400da8f8:	204123        	ssi	f2, a1, 128
400da8fb:	214103        	ssi	f0, a1, 132
400da8fe:	fa5100        	mov.s	f5, f1
400da901:	fa4200        	mov.s	f4, f2
400da904:	512a      	add.n	a5, a1, a2
400da906:	000086        	j	400da90c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3ec>
400da909:	000543        	lsi	f4, a5, 0
400da90c:	4b0450        	olt.s	b0, f4, f5
400da90f:	020076        	bf	b0, 400da915 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3f5>
400da912:	000553        	lsi	f5, a5, 0
400da915:	04c552        	addi	a5, a5, 4
400da918:	ed9567        	bne	a5, a6, 400da909 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3e9>
400da91b:	322142        	l32i	a4, a1, 200
400da91e:	312152        	l32i	a5, a1, 196
400da921:	044133        	ssi	f3, a1, 16
400da924:	170143        	lsi	f4, a1, 92
400da927:	180133        	lsi	f3, a1, 96
400da92a:	076142        	s32i	a4, a1, 28
400da92d:	066152        	s32i	a5, a1, 24
400da930:	054153        	ssi	f5, a1, 20
400da933:	034133        	ssi	f3, a1, 12
400da936:	024193        	ssi	f9, a1, 8
400da939:	014143        	ssi	f4, a1, 4
400da93c:	004173        	ssi	f7, a1, 0
400da93f:	faf840        	rfr	a15, f8
400da942:	fae640        	rfr	a14, f6
400da945:	3d0c      	movi.n	a13, 3
400da947:	70c1c2        	addi	a12, a1, 112
400da94a:	06bd      	mov.n	a11, a6
400da94c:	03ad      	mov.n	a10, a3
400da94e:	d189      	s32i.n	a8, a1, 52
400da950:	0e4103        	ssi	f0, a1, 56
400da953:	0c4113        	ssi	f1, a1, 48
400da956:	0b4123        	ssi	f2, a1, 44
400da959:	fdb525        	call8	400d84ac <tangents::cavern::Cavern::shapedRay(tangents::cavern::Cavern::RayHit&, int const*, unsigned char, float, float, float, float, float, float, float, float, unsigned int, unsigned int&) const>
400da95c:	d188      	l32i.n	a8, a1, 52
400da95e:	0e0103        	lsi	f0, a1, 56
400da961:	0c0113        	lsi	f1, a1, 48
400da964:	0b0123        	lsi	f2, a1, 44
400da967:	c95a16        	beqz	a10, 400da600 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xe0>
400da96a:	ffccc6        	j	400da8a1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x381>
400da96d:	000000        	ill


