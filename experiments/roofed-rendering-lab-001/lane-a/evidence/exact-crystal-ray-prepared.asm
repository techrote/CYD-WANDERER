400da548 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const>:
400da548:	018136        	entry	a1, 192
400da54b:	d70481        	l32r	a8, 400d015c <_stext+0x13c>
400da54e:	fa0650        	wfr	f0, a6
400da551:	fa3850        	wfr	f3, a8
400da554:	fa7c      	movi.n	a10, -1
400da556:	6b0300        	ole.s	b0, f3, f0
400da559:	1b0c      	movi.n	a11, 1
400da55b:	176152        	s32i	a5, a1, 92
400da55e:	0a5d      	mov.n	a5, a10
400da560:	d35b00        	movt	a5, a11, b0
400da563:	146152        	s32i	a5, a1, 80
400da566:	172152        	l32i	a5, a1, 92
400da569:	196172        	s32i	a7, a1, 100
400da56c:	190113        	lsi	f1, a1, 100
400da56f:	1b6122        	s32i	a2, a1, 108
400da572:	2528      	l32i.n	a2, a5, 8
400da574:	6b0310        	ole.s	b0, f3, f1
400da577:	1a6122        	s32i	a2, a1, 104
400da57a:	000513        	lsi	f1, a5, 0
400da57d:	d7f421        	l32r	a2, 400d0550 <_stext+0x530>
400da580:	04c8      	l32i.n	a12, a4, 0
400da582:	14d8      	l32i.n	a13, a4, 4
400da584:	2478      	l32i.n	a7, a4, 8
400da586:	126142        	s32i	a4, a1, 72
400da589:	8ca042        	movi	a4, 140
400da58c:	080c      	movi.n	a8, 0
400da58e:	d3ab00        	movt	a10, a11, b0
400da591:	186162        	s32i	a6, a1, 96
400da594:	fa0010        	abs.s	f0, f0
400da597:	614a      	add.n	a6, a1, a4
400da599:	164113        	ssi	f1, a1, 88
400da59c:	fa1250        	wfr	f1, a2
400da59f:	0689      	s32i.n	a8, a6, 0
400da5a1:	1689      	s32i.n	a8, a6, 4
400da5a3:	045682        	s16i	a8, a6, 8
400da5a6:	034633        	ssi	f3, a6, 12
400da5a9:	085682        	s16i	a8, a6, 16
400da5ac:	124682        	s8i	a8, a6, 18
400da5af:	1c61c2        	s32i	a12, a1, 112
400da5b2:	1d61d2        	s32i	a13, a1, 116
400da5b5:	1e6172        	s32i	a7, a1, 120
400da5b8:	1161a2        	s32i	a10, a1, 68
400da5bb:	4b0010        	olt.s	b0, f0, f1
400da5be:	034d      	mov.n	a4, a3
400da5c0:	010523        	lsi	f2, a5, 4
400da5c3:	020076        	bf	b0, 400da5c9 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x81>
400da5c6:	009bc6        	j	400da839 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2f1>
400da5c9:	d6e5a1        	l32r	a10, 400d0160 <_stext+0x140>
400da5cc:	1821b2        	l32i	a11, a1, 96
400da5cf:	e1c9      	s32i.n	a12, a1, 56
400da5d1:	d1d9      	s32i.n	a13, a1, 52
400da5d3:	0a4123        	ssi	f2, a1, 40
400da5d6:	0c4133        	ssi	f3, a1, 48
400da5d9:	3356e5        	call8	4010db48 <__divsf3>
400da5dc:	fa0a50        	wfr	f0, a10
400da5df:	0c0133        	lsi	f3, a1, 48
400da5e2:	180113        	lsi	f1, a1, 96
400da5e5:	fa0010        	abs.s	f0, f0
400da5e8:	134103        	ssi	f0, a1, 76
400da5eb:	4b0310        	olt.s	b0, f3, f1
400da5ee:	e1c8      	l32i.n	a12, a1, 56
400da5f0:	0d21d2        	l32i	a13, a1, 52
400da5f3:	0a0123        	lsi	f2, a1, 40
400da5f6:	122182        	l32i	a8, a1, 72
400da5f9:	021076        	bt	b0, 400da5ff <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xb7>
400da5fc:	010706        	j	400daa1c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4d4>
400da5ff:	060813        	lsi	f1, a8, 24
400da602:	130103        	lsi	f0, a1, 76
400da605:	190143        	lsi	f4, a1, 100
400da608:	d7d221        	l32r	a2, 400d0550 <_stext+0x530>
400da60b:	2a1100        	mul.s	f1, f1, f0
400da60e:	fa5250        	wfr	f5, a2
400da611:	fa0410        	abs.s	f0, f4
400da614:	4b0050        	olt.s	b0, f0, f5
400da617:	021076        	bt	b0, 400da61d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xd5>
400da61a:	008e46        	j	400da857 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x30f>
400da61d:	d7cd21        	l32r	a2, 400d0554 <_stext+0x534>
400da620:	122132        	l32i	a3, a1, 72
400da623:	1187d0        	slli	a8, a7, 3
400da626:	fa0250        	wfr	f0, a2
400da629:	106122        	s32i	a2, a1, 64
400da62c:	887a      	add.n	a8, a8, a7
400da62e:	240322        	l8ui	a2, a3, 36
400da631:	1188c0        	slli	a8, a8, 4
400da634:	38ca      	add.n	a3, a8, a12
400da636:	276256        	bnez	a2, 400da8b0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x368>
400da639:	122182        	l32i	a8, a1, 72
400da63c:	400822        	l8ui	a2, a8, 64
400da63f:	11a216        	beqz	a2, 400da75d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x215>
400da642:	142152        	l32i	a5, a1, 80
400da645:	1c21b2        	l32i	a11, a1, 112
400da648:	021526        	beqi	a5, 1, 400da64e <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x106>
400da64b:	00fc46        	j	400daa40 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4f8>
400da64e:	d828      	l32i.n	a2, a8, 52
400da650:	c022b0        	sub	a2, a2, a11
400da653:	d21b      	addi.n	a13, a2, 1
400da655:	1a2122        	l32i	a2, a1, 104
400da658:	1d21a2        	l32i	a10, a1, 116
400da65b:	122182        	l32i	a8, a1, 72
400da65e:	0212e6        	bgei	a2, 1, 400da664 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x11c>
400da661:	00f3c6        	j	400daa34 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4ec>
400da664:	e8c8      	l32i.n	a12, a8, 56
400da666:	c0cca0        	sub	a12, a12, a10
400da669:	cc1b      	addi.n	a12, a12, 1
400da66b:	112122        	l32i	a2, a1, 68
400da66e:	1e2172        	l32i	a7, a1, 120
400da671:	122182        	l32i	a8, a1, 72
400da674:	021226        	beqi	a2, 1, 400da67a <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x132>
400da677:	00ebc6        	j	400daa2a <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4e2>
400da67a:	f828      	l32i.n	a2, a8, 60
400da67c:	c02270        	sub	a2, a2, a7
400da67f:	521b      	addi.n	a5, a2, 1
400da681:	2d0b      	addi.n	a2, a13, -1
400da683:	cc0b      	addi.n	a12, a12, -1
400da685:	da3200        	ufloat.s	f3, a2, 0
400da688:	130143        	lsi	f4, a1, 76
400da68b:	160163        	lsi	f6, a1, 88
400da68e:	da5c00        	ufloat.s	f5, a12, 0
400da691:	2a3340        	mul.s	f3, f3, f4
400da694:	2a5560        	mul.s	f5, f5, f6
400da697:	250b      	addi.n	a2, a5, -1
400da699:	da4200        	ufloat.s	f4, a2, 0
400da69c:	100163        	lsi	f6, a1, 64
400da69f:	0a3310        	add.s	f3, f3, f1
400da6a2:	0a5520        	add.s	f5, f5, f2
400da6a5:	2a4460        	mul.s	f4, f4, f6
400da6a8:	4b0530        	olt.s	b0, f5, f3
400da6ab:	0a4400        	add.s	f4, f4, f0
400da6ae:	020076        	bf	b0, 400da6b4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x16c>
400da6b1:	fa3500        	mov.s	f3, f5
400da6b4:	4b0430        	olt.s	b0, f4, f3
400da6b7:	020076        	bf	b0, 400da6bd <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x175>
400da6ba:	fa3400        	mov.s	f3, f4
400da6bd:	d7a751        	l32r	a5, 400d055c <_stext+0x53c>
400da6c0:	020c      	movi.n	a2, 0
400da6c2:	fa5550        	wfr	f5, a5
400da6c5:	2a4350        	mul.s	f4, f3, f5
400da6c8:	1a3340        	sub.s	f3, f3, f4
400da6cb:	300143        	lsi	f4, a1, 192
400da6ce:	4b0340        	olt.s	b0, f3, f4
400da6d1:	cb3400        	movf.s	f3, f4, b0
400da6d4:	4b0130        	olt.s	b0, f1, f3
400da6d7:	021076        	bt	b0, 400da6dd <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x195>
400da6da:	010486        	j	400daaf0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x5a8>
400da6dd:	130153        	lsi	f5, a1, 76
400da6e0:	221b      	addi.n	a2, a2, 1
400da6e2:	0a1150        	add.s	f1, f1, f5
400da6e5:	4b0130        	olt.s	b0, f1, f3
400da6e8:	f11076        	bt	b0, 400da6dd <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x195>
400da6eb:	142152        	l32i	a5, a1, 80
400da6ee:	82c250        	mull	a12, a2, a5
400da6f1:	bbca      	add.n	a11, a11, a12
400da6f3:	4b0230        	olt.s	b0, f2, f3
400da6f6:	00a052        	movi	a5, 0
400da6f9:	170076        	bf	b0, 400da714 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1cc>
400da6fc:	160143        	lsi	f4, a1, 88
400da6ff:	551b      	addi.n	a5, a5, 1
400da701:	0a2240        	add.s	f2, f2, f4
400da704:	4b0230        	olt.s	b0, f2, f3
400da707:	f11076        	bt	b0, 400da6fc <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1b4>
400da70a:	1a2182        	l32i	a8, a1, 104
400da70d:	225a      	add.n	a2, a2, a5
400da70f:	82d580        	mull	a13, a5, a8
400da712:	aada      	add.n	a10, a10, a13
400da714:	4b0030        	olt.s	b0, f0, f3
400da717:	050c      	movi.n	a5, 0
400da719:	230076        	bf	b0, 400da740 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1f8>
400da71c:	100143        	lsi	f4, a1, 64
400da71f:	551b      	addi.n	a5, a5, 1
400da721:	0a0040        	add.s	f0, f0, f4
400da724:	4b0030        	olt.s	b0, f0, f3
400da727:	f11076        	bt	b0, 400da71c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1d4>
400da72a:	112182        	l32i	a8, a1, 68
400da72d:	225a      	add.n	a2, a2, a5
400da72f:	82d580        	mull	a13, a5, a8
400da732:	115dd0        	slli	a5, a13, 3
400da735:	8055d0        	add	a5, a5, a13
400da738:	1155c0        	slli	a5, a5, 4
400da73b:	77da      	add.n	a7, a7, a13
400da73d:	80cc50        	add	a12, a12, a5
400da740:	745020        	extui	a5, a2, 0, 8
400da743:	034652        	s8i	a5, a6, 3
400da746:	124652        	s8i	a5, a6, 18
400da749:	1c61b2        	s32i	a11, a1, 112
400da74c:	1d61a2        	s32i	a10, a1, 116
400da74f:	1e6172        	s32i	a7, a1, 120
400da752:	dfa052        	movi	a5, 223
400da755:	33ca      	add.n	a3, a3, a12
400da757:	02b527        	bgeu	a5, a2, 400da75d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x215>
400da75a:	00a9c6        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da75d:	112182        	l32i	a8, a1, 68
400da760:	037d      	mov.n	a7, a3
400da762:	1158d0        	slli	a5, a8, 3
400da765:	558a      	add.n	a5, a5, a8
400da767:	1155c0        	slli	a5, a5, 4
400da76a:	156152        	s32i	a5, a1, 84
400da76d:	043d      	mov.n	a3, a4
400da76f:	001e86        	j	400da7ed <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2a5>
400da772:	00          	.byte 00
400da773:	00          	.byte 00
400da774:	00          	.byte 00
400da775:	4b0200        	olt.s	b0, f2, f0
400da778:	021076        	bt	b0, 400da77e <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x236>
400da77b:	005886        	j	400da8e1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x399>
400da77e:	300153        	lsi	f5, a1, 192
400da781:	4b0520        	olt.s	b0, f5, f2
400da784:	020076        	bf	b0, 400da78a <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x242>
400da787:	009e86        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da78a:	1d2152        	l32i	a5, a1, 116
400da78d:	1a2142        	l32i	a4, a1, 104
400da790:	160143        	lsi	f4, a1, 88
400da793:	545a      	add.n	a5, a4, a5
400da795:	bb0c      	movi.n	a11, 11
400da797:	1d6152        	s32i	a5, a1, 116
400da79a:	0a3420        	add.s	f3, f4, f2
400da79d:	1a0c      	movi.n	a10, 1
400da79f:	01bb57        	bgeu	a11, a5, 400da7a4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x25c>
400da7a2:	0a0c      	movi.n	a10, 0
400da7a4:	0f4123        	ssi	f2, a1, 60
400da7a7:	74a0a0        	extui	a10, a10, 0, 8
400da7aa:	fa2300        	mov.s	f2, f3
400da7ad:	150c      	movi.n	a5, 1
400da7af:	221b      	addi.n	a2, a2, 1
400da7b1:	034622        	s8i	a2, a6, 3
400da7b4:	24da16        	beqz	a10, 400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da7b7:	11a7f0        	slli	a10, a7, 1
400da7ba:	a3aa      	add.n	a10, a3, a10
400da7bc:	1d2142        	l32i	a4, a1, 116
400da7bf:	011aa2        	l16ui	a10, a10, 2
400da7c2:	1e5a47        	bbc	a10, a4, 400da7e4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x29c>
400da7c5:	04cd      	mov.n	a12, a4
400da7c7:	07bd      	mov.n	a11, a7
400da7c9:	20a330        	or	a10, a3, a3
400da7cc:	0e4103        	ssi	f0, a1, 56
400da7cf:	0b4113        	ssi	f1, a1, 44
400da7d2:	0a4123        	ssi	f2, a1, 40
400da7d5:	fd5465        	call8	400d7d1c <_ZNK8tangents6cavern6Cavern14columnMaterialEji$part$8>
400da7d8:	0e0103        	lsi	f0, a1, 56
400da7db:	0b0113        	lsi	f1, a1, 44
400da7de:	0a0123        	lsi	f2, a1, 40
400da7e1:	137a56        	bnez	a10, 400da91c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3d4>
400da7e4:	e0a052        	movi	a5, 224
400da7e7:	029257        	bne	a2, a5, 400da7ed <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2a5>
400da7ea:	0085c6        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da7ed:	4b0120        	olt.s	b0, f1, f2
400da7f0:	021076        	bt	b0, 400da7f6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2ae>
400da7f3:	ffdf86        	j	400da775 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x22d>
400da7f6:	4b0100        	olt.s	b0, f1, f0
400da7f9:	021076        	bt	b0, 400da7ff <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2b7>
400da7fc:	003846        	j	400da8e1 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x399>
400da7ff:	300133        	lsi	f3, a1, 192
400da802:	4b0310        	olt.s	b0, f3, f1
400da805:	020076        	bf	b0, 400da80b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2c3>
400da808:	007e46        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da80b:	1c2152        	l32i	a5, a1, 112
400da80e:	142142        	l32i	a4, a1, 80
400da811:	130143        	lsi	f4, a1, 76
400da814:	545a      	add.n	a5, a4, a5
400da816:	8fa0b2        	movi	a11, 143
400da819:	1c6152        	s32i	a5, a1, 112
400da81c:	774a      	add.n	a7, a7, a4
400da81e:	0a3410        	add.s	f3, f4, f1
400da821:	1a0c      	movi.n	a10, 1
400da823:	01bb57        	bgeu	a11, a5, 400da828 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x2e0>
400da826:	0a0c      	movi.n	a10, 0
400da828:	0f4113        	ssi	f1, a1, 60
400da82b:	74a0a0        	extui	a10, a10, 0, 8
400da82e:	fa1300        	mov.s	f1, f3
400da831:	050c      	movi.n	a5, 0
400da833:	ffde06        	j	400da7af <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x267>
400da836:	00          	.byte 00
400da837:	00          	.byte 00
400da838:	00          	.byte 00
400da839:	d74621        	l32r	a2, 400d0554 <_stext+0x534>
400da83c:	190143        	lsi	f4, a1, 100
400da83f:	fa1250        	wfr	f1, a2
400da842:	136122        	s32i	a2, a1, 76
400da845:	d74221        	l32r	a2, 400d0550 <_stext+0x530>
400da848:	fa0410        	abs.s	f0, f4
400da84b:	fa5250        	wfr	f5, a2
400da84e:	4b0050        	olt.s	b0, f0, f5
400da851:	020076        	bf	b0, 400da857 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x30f>
400da854:	ff7146        	j	400da61d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xd5>
400da857:	d642a1        	l32r	a10, 400d0160 <_stext+0x140>
400da85a:	fab440        	rfr	a11, f4
400da85d:	0e61c2        	s32i	a12, a1, 56
400da860:	0d61d2        	s32i	a13, a1, 52
400da863:	0b4113        	ssi	f1, a1, 44
400da866:	0a4123        	ssi	f2, a1, 40
400da869:	0c4133        	ssi	f3, a1, 48
400da86c:	332da5        	call8	4010db48 <__divsf3>
400da86f:	fa0a50        	wfr	f0, a10
400da872:	0c0133        	lsi	f3, a1, 48
400da875:	190143        	lsi	f4, a1, 100
400da878:	fa0010        	abs.s	f0, f0
400da87b:	104103        	ssi	f0, a1, 64
400da87e:	4b0340        	olt.s	b0, f3, f4
400da881:	e1c8      	l32i.n	a12, a1, 56
400da883:	d1d8      	l32i.n	a13, a1, 52
400da885:	0b0113        	lsi	f1, a1, 44
400da888:	0a0123        	lsi	f2, a1, 40
400da88b:	122182        	l32i	a8, a1, 72
400da88e:	021076        	bt	b0, 400da894 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x34c>
400da891:	0063c6        	j	400daa24 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4dc>
400da894:	080803        	lsi	f0, a8, 32
400da897:	122132        	l32i	a3, a1, 72
400da89a:	1187d0        	slli	a8, a7, 3
400da89d:	100143        	lsi	f4, a1, 64
400da8a0:	887a      	add.n	a8, a8, a7
400da8a2:	240322        	l8ui	a2, a3, 36
400da8a5:	1188c0        	slli	a8, a8, 4
400da8a8:	2a0040        	mul.s	f0, f0, f4
400da8ab:	38ca      	add.n	a3, a8, a12
400da8ad:	d88216        	beqz	a2, 400da639 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xf1>
400da8b0:	312152        	l32i	a5, a1, 196
400da8b3:	958c      	beqz.n	a5, 400da8c0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x378>
400da8b5:	5d0b      	addi.n	a5, a13, -1
400da8b7:	0575f6        	bgeui	a5, 7, 400da8c0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x378>
400da8ba:	023266        	bnei	a2, 3, 400da8c0 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x378>
400da8bd:	006306        	j	400daa4d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x505>
400da8c0:	1b21a2        	l32i	a10, a1, 108
400da8c3:	0256c2        	s16i	a12, a6, 4
400da8c6:	130c      	movi.n	a3, 1
400da8c8:	4c1c      	movi.n	a12, 20
400da8ca:	20b660        	or	a11, a6, a6
400da8cd:	014622        	s8i	a2, a6, 1
400da8d0:	004632        	s8i	a3, a6, 0
400da8d3:	0356d2        	s16i	a13, a6, 6
400da8d6:	045672        	s16i	a7, a6, 8
400da8d9:	abaa65        	call8	40086380 <memcpy>
400da8dc:	1b2122        	l32i	a2, a1, 108
400da8df:	f01d      	retw.n
400da8e1:	300153        	lsi	f5, a1, 192
400da8e4:	4b0500        	olt.s	b0, f5, f0
400da8e7:	020076        	bf	b0, 400da8ed <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3a5>
400da8ea:	0045c6        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da8ed:	1e2152        	l32i	a5, a1, 120
400da8f0:	112182        	l32i	a8, a1, 68
400da8f3:	152142        	l32i	a4, a1, 84
400da8f6:	585a      	add.n	a5, a8, a5
400da8f8:	100143        	lsi	f4, a1, 64
400da8fb:	774a      	add.n	a7, a7, a4
400da8fd:	1e6152        	s32i	a5, a1, 120
400da900:	b41c      	movi.n	a4, 27
400da902:	0a3400        	add.s	f3, f4, f0
400da905:	1a0c      	movi.n	a10, 1
400da907:	01b457        	bgeu	a4, a5, 400da90c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3c4>
400da90a:	0a0c      	movi.n	a10, 0
400da90c:	0f4103        	ssi	f0, a1, 60
400da90f:	74a0a0        	extui	a10, a10, 0, 8
400da912:	fa0300        	mov.s	f0, f3
400da915:	250c      	movi.n	a5, 2
400da917:	ffa506        	j	400da7af <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x267>
400da91a:	00          	.byte 00
400da91b:	00          	.byte 00
400da91c:	024652        	s8i	a5, a6, 2
400da91f:	312152        	l32i	a5, a1, 196
400da922:	0c0516        	beqz	a5, 400da9e6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x49e>
400da925:	023a26        	beqi	a10, 3, 400da92b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3e3>
400da928:	002e86        	j	400da9e6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x49e>
400da92b:	315f40        	srai	a5, a4, 31
400da92e:	c05540        	sub	a5, a5, a4
400da931:	0b15d6        	bgez	a5, 400da9e6 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x49e>
400da934:	0284a6        	blti	a4, 8, 400da93a <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x3f2>
400da937:	003686        	j	400daa15 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4cd>
400da93a:	122182        	l32i	a8, a1, 72
400da93d:	172142        	l32i	a4, a1, 92
400da940:	2858      	l32i.n	a5, a8, 8
400da942:	08b8      	l32i.n	a11, a8, 0
400da944:	ca7500        	float.s	f7, a5, 0
400da947:	050833        	lsi	f3, a8, 20
400da94a:	18a8      	l32i.n	a10, a8, 4
400da94c:	030883        	lsi	f8, a8, 12
400da94f:	ca5b00        	float.s	f5, a11, 0
400da952:	040843        	lsi	f4, a8, 16
400da955:	ca6a00        	float.s	f6, a10, 0
400da958:	0a7730        	add.s	f7, f7, f3
400da95b:	300133        	lsi	f3, a1, 192
400da95e:	0a5580        	add.s	f5, f5, f8
400da961:	030483        	lsi	f8, a4, 12
400da964:	80a042        	movi	a4, 128
400da967:	0a6640        	add.s	f6, f6, f4
400da96a:	224133        	ssi	f3, a1, 136
400da96d:	1f4113        	ssi	f1, a1, 124
400da970:	204123        	ssi	f2, a1, 128
400da973:	214103        	ssi	f0, a1, 132
400da976:	fa4100        	mov.s	f4, f1
400da979:	fa3200        	mov.s	f3, f2
400da97c:	514a      	add.n	a5, a1, a4
400da97e:	000086        	j	400da984 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x43c>
400da981:	000533        	lsi	f3, a5, 0
400da984:	4b0340        	olt.s	b0, f3, f4
400da987:	020076        	bf	b0, 400da98d <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x445>
400da98a:	000543        	lsi	f4, a5, 0
400da98d:	04c552        	addi	a5, a5, 4
400da990:	ed9567        	bne	a5, a6, 400da981 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x439>
400da993:	0f0133        	lsi	f3, a1, 60
400da996:	322142        	l32i	a4, a1, 200
400da999:	312152        	l32i	a5, a1, 196
400da99c:	054143        	ssi	f4, a1, 20
400da99f:	044133        	ssi	f3, a1, 16
400da9a2:	190143        	lsi	f4, a1, 100
400da9a5:	180133        	lsi	f3, a1, 96
400da9a8:	076142        	s32i	a4, a1, 28
400da9ab:	066152        	s32i	a5, a1, 24
400da9ae:	034143        	ssi	f4, a1, 12
400da9b1:	024183        	ssi	f8, a1, 8
400da9b4:	014133        	ssi	f3, a1, 4
400da9b7:	004173        	ssi	f7, a1, 0
400da9ba:	faf640        	rfr	a15, f6
400da9bd:	fae540        	rfr	a14, f5
400da9c0:	3d0c      	movi.n	a13, 3
400da9c2:	70c1c2        	addi	a12, a1, 112
400da9c5:	06bd      	mov.n	a11, a6
400da9c7:	03ad      	mov.n	a10, a3
400da9c9:	0e4103        	ssi	f0, a1, 56
400da9cc:	0b4113        	ssi	f1, a1, 44
400da9cf:	0a4123        	ssi	f2, a1, 40
400da9d2:	fdb025        	call8	400d84d4 <tangents::cavern::Cavern::shapedRay(tangents::cavern::Cavern::RayHit&, int const*, unsigned char, float, float, float, float, float, float, float, float, unsigned int, unsigned int&) const>
400da9d5:	0e0103        	lsi	f0, a1, 56
400da9d8:	0b0113        	lsi	f1, a1, 44
400da9db:	0a0123        	lsi	f2, a1, 40
400da9de:	3aec      	bnez.n	a10, 400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400da9e0:	0246a2        	s8i	a10, a6, 2
400da9e3:	ff7f46        	j	400da7e4 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x29c>
400da9e6:	047d      	mov.n	a7, a4
400da9e8:	1c2132        	l32i	a3, a1, 112
400da9eb:	1e2122        	l32i	a2, a1, 120
400da9ee:	0f0103        	lsi	f0, a1, 60
400da9f1:	140c      	movi.n	a4, 1
400da9f3:	004642        	s8i	a4, a6, 0
400da9f6:	0146a2        	s8i	a10, a6, 1
400da9f9:	025632        	s16i	a3, a6, 4
400da9fc:	035672        	s16i	a7, a6, 6
400da9ff:	045622        	s16i	a2, a6, 8
400daa02:	034603        	ssi	f0, a6, 12
400daa05:	1b21a2        	l32i	a10, a1, 108
400daa08:	4c1c      	movi.n	a12, 20
400daa0a:	20b660        	or	a11, a6, a6
400daa0d:	ab9725        	call8	40086380 <memcpy>
400daa10:	1b2122        	l32i	a2, a1, 108
400daa13:	f01d      	retw.n
400daa15:	047d      	mov.n	a7, a4
400daa17:	3a0c      	movi.n	a10, 3
400daa19:	fff2c6        	j	400da9e8 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4a0>
400daa1c:	030813        	lsi	f1, a8, 12
400daa1f:	fef7c6        	j	400da602 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xba>
400daa22:	00          	.byte 00
400daa23:	00          	.byte 00
400daa24:	050803        	lsi	f0, a8, 20
400daa27:	ff9b06        	j	400da897 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x34f>
400daa2a:	c828      	l32i.n	a2, a8, 48
400daa2c:	c02720        	sub	a2, a7, a2
400daa2f:	521b      	addi.n	a5, a2, 1
400daa31:	ff1306        	j	400da681 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x139>
400daa34:	b8c8      	l32i.n	a12, a8, 44
400daa36:	c0cac0        	sub	a12, a10, a12
400daa39:	cc1b      	addi.n	a12, a12, 1
400daa3b:	ff0b06        	j	400da66b <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x123>
400daa3e:	00          	.byte 00
400daa3f:	00          	.byte 00
400daa40:	122182        	l32i	a8, a1, 72
400daa43:	a828      	l32i.n	a2, a8, 40
400daa45:	c02b20        	sub	a2, a11, a2
400daa48:	d21b      	addi.n	a13, a2, 1
400daa4a:	ff01c6        	j	400da655 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x10d>
400daa4d:	122182        	l32i	a8, a1, 72
400daa50:	ca8700        	float.s	f8, a7, 0
400daa53:	050843        	lsi	f4, a8, 20
400daa56:	030893        	lsi	f9, a8, 12
400daa59:	172152        	l32i	a5, a1, 92
400daa5c:	ca6c00        	float.s	f6, a12, 0
400daa5f:	040853        	lsi	f5, a8, 16
400daa62:	ca7d00        	float.s	f7, a13, 0
400daa65:	0a8840        	add.s	f8, f8, f4
400daa68:	300143        	lsi	f4, a1, 192
400daa6b:	0a6690        	add.s	f6, f6, f9
400daa6e:	030593        	lsi	f9, a5, 12
400daa71:	80a052        	movi	a5, 128
400daa74:	0a7750        	add.s	f7, f7, f5
400daa77:	224143        	ssi	f4, a1, 136
400daa7a:	1f4113        	ssi	f1, a1, 124
400daa7d:	204123        	ssi	f2, a1, 128
400daa80:	214103        	ssi	f0, a1, 132
400daa83:	fa5100        	mov.s	f5, f1
400daa86:	fa4200        	mov.s	f4, f2
400daa89:	215a      	add.n	a2, a1, a5
400daa8b:	000106        	j	400daa93 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x54b>
400daa8e:	00          	.byte 00
400daa8f:	00          	.byte 00
400daa90:	000243        	lsi	f4, a2, 0
400daa93:	4b0450        	olt.s	b0, f4, f5
400daa96:	020076        	bf	b0, 400daa9c <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x554>
400daa99:	000253        	lsi	f5, a2, 0
400daa9c:	04c222        	addi	a2, a2, 4
400daa9f:	ed9267        	bne	a2, a6, 400daa90 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x548>
400daaa2:	322182        	l32i	a8, a1, 200
400daaa5:	312122        	l32i	a2, a1, 196
400daaa8:	044133        	ssi	f3, a1, 16
400daaab:	180143        	lsi	f4, a1, 96
400daaae:	190133        	lsi	f3, a1, 100
400daab1:	076182        	s32i	a8, a1, 28
400daab4:	066122        	s32i	a2, a1, 24
400daab7:	054153        	ssi	f5, a1, 20
400daaba:	034133        	ssi	f3, a1, 12
400daabd:	024193        	ssi	f9, a1, 8
400daac0:	014143        	ssi	f4, a1, 4
400daac3:	004183        	ssi	f8, a1, 0
400daac6:	faf740        	rfr	a15, f7
400daac9:	fae640        	rfr	a14, f6
400daacc:	3d0c      	movi.n	a13, 3
400daace:	70c1c2        	addi	a12, a1, 112
400daad1:	06bd      	mov.n	a11, a6
400daad3:	04ad      	mov.n	a10, a4
400daad5:	0e4103        	ssi	f0, a1, 56
400daad8:	0b4113        	ssi	f1, a1, 44
400daadb:	0a4123        	ssi	f2, a1, 40
400daade:	fd9f65        	call8	400d84d4 <tangents::cavern::Cavern::shapedRay(tangents::cavern::Cavern::RayHit&, int const*, unsigned char, float, float, float, float, float, float, float, float, unsigned int, unsigned int&) const>
400daae1:	0e0103        	lsi	f0, a1, 56
400daae4:	0b0113        	lsi	f1, a1, 44
400daae7:	0a0123        	lsi	f2, a1, 40
400daaea:	b4ba16        	beqz	a10, 400da639 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0xf1>
400daaed:	ffc506        	j	400daa05 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x4bd>
400daaf0:	02cd      	mov.n	a12, a2
400daaf2:	feff46        	j	400da6f3 <tangents::cavern::Cavern::rayPrepared(tangents::cavern::Cavern::RayOrigin const&, tangents::cavern::Cavern::RayY const&, float, float, float, unsigned int, unsigned int&) const+0x1ab>
400daaf5:	000000        	ill


