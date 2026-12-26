Memory Manager Slabs {#p_Malterlib_Memory_MemoryManagerSlabs}
====================

The tables are for the Bitmap flavor, the default, with 4 KiB pages and the default settings. The number of sub slabs and
the size of the header depend on the metadata of the flavor. The sizes up to 16 are those of the small sub slabs, which only
the other flavors use.

All services allocations sizes
------------------------------

|	Size	|	Slab type		|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	:----	----:	|	----:	|	----:	|		|
|	1	|	Type	0	|	4096	|		|		|
|	2	|	Type	0	|	4096	|		|		|
|	4	|	Type	0	|	4096	|		|		|
|	8	|	Type	0	|	4096	|		|		|
|	12	|	Type	0	|	4096	|		|		|
|	16	|	Type	0	|	4096	|		|		|
|	20	|	Type	2	|	20480	|		|		|
|	24	|	Type	4	|	12288	|		|		|
|	28	|	Type	6	|	28672	|		|		|
|	32	|	Type	0	|	4096	|		|		|
|	36	|	Type	1	|	36864	|		|		|
|	40	|	Type	2	|	20480	|		|		|
|	44	|	Type	3	|	45056	|		|		|
|	48	|	Type	4	|	12288	|		|		|
|	52	|	Type	5	|	53248	|		|		|
|	56	|	Type	6	|	28672	|		|		|
|	60	|	Type	7	|	61440	|		|		|
|	64	|	Type	0	|	4096	|		|		|
|	72	|	Type	1	|	36864	|		|		|
|	80	|	Type	2	|	20480	|		|		|
|	88	|	Type	3	|	45056	|		|		|
|	96	|	Type	4	|	12288	|		|		|
|	104	|	Type	5	|	53248	|		|		|
|	112	|	Type	6	|	28672	|		|		|
|	120	|	Type	7	|	61440	|		|		|
|	128	|	Type	0	|	4096	|		|		|
|	144	|	Type	1	|	36864	|		|		|
|	160	|	Type	2	|	20480	|		|		|
|	176	|	Type	3	|	45056	|		|		|
|	192	|	Type	4	|	12288	|		|		|
|	208	|	Type	5	|	53248	|		|		|
|	224	|	Type	6	|	28672	|		|		|
|	240	|	Type	7	|	61440	|		|		|
|	256	|	Type	0	|	4096	|		|		|
|	288	|	Type	1	|	36864	|		|		|
|	320	|	Type	2	|	20480	|		|		|
|	352	|	Type	3	|	45056	|		|		|
|	384	|	Type	4	|	12288	|		|		|
|	416	|	Type	5	|	53248	|		|		|
|	448	|	Type	6	|	28672	|		|		|
|	480	|	Type	7	|	61440	|		|		|
|	512	|	Type	0	|	4096	|		|		|
|	576	|	Type	1	|	36864	|		|		|
|	640	|	Type	2	|	20480	|		|		|
|	704	|	Type	3	|	45056	|		|		|
|	768	|	Type	4	|	12288	|		|		|
|	832	|	Type	5	|	53248	|		|		|
|	896	|	Type	6	|	28672	|		|		|
|	960	|	Type	7	|	61440	|		|		|
|	1024	|	Type	0	|	4096	|		|		|
|	1152	|	Type	1	|	36864	|		|		|
|	1280	|	Type	2	|	20480	|		|		|
|	1408	|	Type	3	|	45056	|		|		|
|	1536	|	Type	4	|	12288	|		|		|
|	1664	|	Type	5	|	53248	|		|		|
|	1792	|	Type	6	|	28672	|		|		|
|	1920	|	Type	7	|	61440	|		|		|
|	2048	|	Type	0	|	4096	|		|		|
|	2304	|	Type	1	|	36864	|		|		|
|	2560	|	Type	2	|	20480	|		|		|
|	2816	|	Type	3	|	45056	|		|		|
|	3072	|	Type	4	|	12288	|		|		|
|	3328	|	Type	5	|	53248	|		|		|
|	3584	|	Type	6	|	28672	|		|		|
|	3840	|	Type	7	|	61440	|		|		|
|	4096	|	Type	0	|	4096	|	1	|		|
|	4608	|	Type	1	|	36864	|		|		|
|	5120	|	Type	2	|	20480	|		|		|
|	5632	|	Type	3	|	45056	|		|		|
|	6144	|	Type	4	|	12288	|		|		|
|	6656	|	Type	5	|	53248	|		|		|
|	7168	|	Type	6	|	28672	|		|		|
|	7680	|	Type	7	|	61440	|		|		|
|	8192	|	Type	0	|	4096	|	2	|	0.02%	|
|	9216	|	Type	1	|	36864	|		|		|
|	10240	|	Type	2	|	20480	|		|		|
|	11264	|	Type	3	|	45056	|		|		|
|	12288	|	Type	4	|	12288	|	1	|		|
|	13312	|	Type	5	|	53248	|		|		|
|	14336	|	Type	6	|	28672	|		|		|
|	15360	|	Type	7	|	61440	|		|		|
|	16384	|	Type	0	|	4096	|	4	|	0.07%	|
|	18432	|	Type	1	|	36864	|		|		|
|	20480	|	Type	2	|	20480	|	1	|		|
|	22528	|	Type	3	|	45056	|		|		|
|	24576	|	Type	4	|	12288	|	2	|	0.07%	|
|	26624	|	Type	5	|	53248	|		|		|
|	28672	|	Type	6	|	28672	|	1	|		|
|	30720	|	Type	7	|	61440	|		|		|
|	32768	|	Type	0	|	4096	|	8	|	0.07%	|
|	36864	|	Type	1	|	36864	|	1	|		|
|	40960	|	Type	2	|	20480	|	2	|	0.12%	|
|	45056	|	Type	3	|	45056	|	1	|		|
|	49152	|	Type	4	|	12288	|	4	|	0.07%	|
|	53248	|	Type	5	|	53248	|	1	|		|
|	57344	|	Type	6	|	28672	|	2	|		|
|	61440	|	Type	7	|	61440	|	1	|		|
|	65536	|	Type	0	|	4096	|	16	|	0.27%	|
|	73728	|	Type	1	|	36864	|	2	|		|
|	81920	|	Type	2	|	20480	|	4	|	0.12%	|
|	90112	|	Type	3	|	45056	|	2	|	0.27%	|
|	98304	|	Type	4	|	12288	|	8	|	0.07%	|
|	106496	|	Type	5	|	53248	|	2	|		|
|	114688	|	Type	6	|	28672	|	4	|		|
|	122880	|	Type	7	|	61440	|	2	|		|
|	131072	|	Type	0	|	4096	|	32	|	0.67%	|
|	147456	|	Type	1	|	36864	|	4	|	0.44%	|
|	163840	|	Type	2	|	20480	|	8	|	0.12%	|
|	180224	|	Type	3	|	45056	|	4	|	0.81%	|
|	196608	|	Type	4	|	12288	|	16	|	0.07%	|
|	212992	|	Type	5	|	53248	|	4	|	0.64%	|
|	229376	|	Type	6	|	28672	|	8	|		|
|	245760	|	Type	7	|	61440	|	4	|		|
|	262144	|	Type	0	|	4096	|	64	|	0.67%	|
|	294912	|	Type	1	|	36864	|	8	|	1.32%	|
|	327680	|	Type	2	|	20480	|	16	|	0.12%	|
|	360448	|	Type	3	|	45056	|	8	|	0.81%	|
|	393216	|	Type	4	|	12288	|	32	|	1.25%	|
|	425984	|	Type	5	|	53248	|	8	|	0.64%	|
|	458752	|	Type	6	|	28672	|	16	|	1.37%	|
|	491520	|	Type	7	|	61440	|	8	|		|
|	524288	|	Type	0	|	4096	|	128	|	2.24%	|
|	589824	|	Type	1	|	36864	|	16	|	1.32%	|
|	655360	|	Type	2	|	20480	|	32	|	2.08%	|
|	720896	|	Type	3	|	45056	|	16	|	0.81%	|
|	786432	|	Type	4	|	12288	|	64	|	1.25%	|
|	851968	|	Type	5	|	53248	|	16	|	3.18%	|
|	917504	|	Type	6	|	28672	|	32	|	1.37%	|
|	983040	|	Type	7	|	61440	|	16	|		|
|	1048576	|	Type	0	|	4096	|	256	|	5.40%	|
|	1179648	|	Type	1	|	36864	|	32	|	1.32%	|
|	1310720	|	Type	2	|	20480	|	64	|	6.00%	|
|	1441792	|	Type	3	|	45056	|	32	|	5.12%	|
|	1572864	|	Type	4	|	12288	|	128	|	5.95%	|
|	1703936	|	Type	5	|	53248	|	32	|	8.28%	|
|	1835008	|	Type	6	|	28672	|	64	|	1.37%	|
|	1966080	|	Type	7	|	61440	|	32	|	5.88%	|

### Slab type 0

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	1	|
|	Sub slab size	|	4096	|
|	Sub slabs	|	4059	|
|	Header size	|	151552	|
|	Internal fragmentation	|	0	|
|	Total overhead	|	0.90%	|

#### Serviced allocation sizes

Small allocations are served through special sub slabs that keep track of allocations with doubly linked indices that index within the sub slab. 1 byte allocations have uint8 indices while the other sizes use uint16 indices.

Each sub slab of small allocations contains a header that contributes to the overhead, and in some cases internal fragmentation. The header is 56 bytes for 1 byte allocations and 24 bytes for the other sizes.

|	Size	|	Slab type		|	Sub size	|	Total overhead	|
|	----:	|	:----	----:	|	----:	|		|
|	1	|	Small	1	|	4096	|	1.66%	|
|	2	|	Small	2	|	4096	|	0.88%	|
|	4	|	Small	4	|	4096	|	0.88%	|
|	8	|	Small	8	|	4096	|	0.88%	|
|	12	|	Small	12	|	4096	|	0.98%	|
|	16	|	Small	16	|	4096	|	1.07%	|

Normal sizes serviced

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	32	|	4096	|		|		|
|	64	|	4096	|		|		|
|	128	|	4096	|		|		|
|	256	|	4096	|		|		|
|	512	|	4096	|		|		|
|	1024	|	4096	|		|		|
|	2048	|	4096	|		|		|
|	4096	|	4096	|	1	|		|
|	8192	|	4096	|	2	|	0.02%	|
|	16384	|	4096	|	4	|	0.07%	|
|	32768	|	4096	|	8	|	0.07%	|
|	65536	|	4096	|	16	|	0.27%	|
|	131072	|	4096	|	32	|	0.67%	|
|	262144	|	4096	|	64	|	0.67%	|
|	524288	|	4096	|	128	|	2.24%	|
|	1048576	|	4096	|	256	|	5.40%	|

### Slab type 1

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	9	|
|	Sub slab size	|	36864	|
|	Sub slabs	|	454	|
|	Header size	|	24576	|
|	Internal fragmentation	|	16384	|
|	Total overhead	|	0.24%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	36	|	36864	|		|		|
|	72	|	36864	|		|		|
|	144	|	36864	|		|		|
|	288	|	36864	|		|		|
|	576	|	36864	|		|		|
|	1152	|	36864	|		|		|
|	2304	|	36864	|		|		|
|	4608	|	36864	|		|		|
|	9216	|	36864	|		|		|
|	18432	|	36864	|		|		|
|	36864	|	36864	|	1	|		|
|	73728	|	36864	|	2	|		|
|	147456	|	36864	|	4	|	0.44%	|
|	294912	|	36864	|	8	|	1.32%	|
|	589824	|	36864	|	16	|	1.32%	|
|	1179648	|	36864	|	32	|	1.32%	|

### Slab type 2

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	5	|
|	Sub slab size	|	20480	|
|	Sub slabs	|	817	|
|	Header size	|	36864	|
|	Internal fragmentation	|	8192	|
|	Total overhead	|	0.27%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	20	|	20480	|		|		|
|	40	|	20480	|		|		|
|	80	|	20480	|		|		|
|	160	|	20480	|		|		|
|	320	|	20480	|		|		|
|	640	|	20480	|		|		|
|	1280	|	20480	|		|		|
|	2560	|	20480	|		|		|
|	5120	|	20480	|		|		|
|	10240	|	20480	|		|		|
|	20480	|	20480	|	1	|		|
|	40960	|	20480	|	2	|	0.12%	|
|	81920	|	20480	|	4	|	0.12%	|
|	163840	|	20480	|	8	|	0.12%	|
|	327680	|	20480	|	16	|	0.12%	|
|	655360	|	20480	|	32	|	2.08%	|
|	1310720	|	20480	|	64	|	6.00%	|

### Slab type 3

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	11	|
|	Sub slab size	|	45056	|
|	Sub slabs	|	371	|
|	Header size	|	20480	|
|	Internal fragmentation	|	40960	|
|	Total overhead	|	0.37%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	44	|	45056	|		|		|
|	88	|	45056	|		|		|
|	176	|	45056	|		|		|
|	352	|	45056	|		|		|
|	704	|	45056	|		|		|
|	1408	|	45056	|		|		|
|	2816	|	45056	|		|		|
|	5632	|	45056	|		|		|
|	11264	|	45056	|		|		|
|	22528	|	45056	|		|		|
|	45056	|	45056	|	1	|		|
|	90112	|	45056	|	2	|	0.27%	|
|	180224	|	45056	|	4	|	0.81%	|
|	360448	|	45056	|	8	|	0.81%	|
|	720896	|	45056	|	16	|	0.81%	|
|	1441792	|	45056	|	32	|	5.12%	|

### Slab type 4

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	3	|
|	Sub slab size	|	12288	|
|	Sub slabs	|	1361	|
|	Header size	|	53248	|
|	Internal fragmentation	|	0	|
|	Total overhead	|	0.32%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	24	|	12288	|		|		|
|	48	|	12288	|		|		|
|	96	|	12288	|		|		|
|	192	|	12288	|		|		|
|	384	|	12288	|		|		|
|	768	|	12288	|		|		|
|	1536	|	12288	|		|		|
|	3072	|	12288	|		|		|
|	6144	|	12288	|		|		|
|	12288	|	12288	|	1	|		|
|	24576	|	12288	|	2	|	0.07%	|
|	49152	|	12288	|	4	|	0.07%	|
|	98304	|	12288	|	8	|	0.07%	|
|	196608	|	12288	|	16	|	0.07%	|
|	393216	|	12288	|	32	|	1.25%	|
|	786432	|	12288	|	64	|	1.25%	|
|	1572864	|	12288	|	128	|	5.95%	|

### Slab type 5

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	13	|
|	Sub slab size	|	53248	|
|	Sub slabs	|	314	|
|	Header size	|	16384	|
|	Internal fragmentation	|	40960	|
|	Total overhead	|	0.34%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	52	|	53248	|		|		|
|	104	|	53248	|		|		|
|	208	|	53248	|		|		|
|	416	|	53248	|		|		|
|	832	|	53248	|		|		|
|	1664	|	53248	|		|		|
|	3328	|	53248	|		|		|
|	6656	|	53248	|		|		|
|	13312	|	53248	|		|		|
|	26624	|	53248	|		|		|
|	53248	|	53248	|	1	|		|
|	106496	|	53248	|	2	|		|
|	212992	|	53248	|	4	|	0.64%	|
|	425984	|	53248	|	8	|	0.64%	|
|	851968	|	53248	|	16	|	3.18%	|
|	1703936	|	53248	|	32	|	8.28%	|

### Slab type 6

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	7	|
|	Sub slab size	|	28672	|
|	Sub slabs	|	584	|
|	Header size	|	28672	|
|	Internal fragmentation	|	4096	|
|	Total overhead	|	0.20%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	28	|	28672	|		|		|
|	56	|	28672	|		|		|
|	112	|	28672	|		|		|
|	224	|	28672	|		|		|
|	448	|	28672	|		|		|
|	896	|	28672	|		|		|
|	1792	|	28672	|		|		|
|	3584	|	28672	|		|		|
|	7168	|	28672	|		|		|
|	14336	|	28672	|		|		|
|	28672	|	28672	|	1	|		|
|	57344	|	28672	|	2	|		|
|	114688	|	28672	|	4	|		|
|	229376	|	28672	|	8	|		|
|	458752	|	28672	|	16	|	1.37%	|
|	917504	|	28672	|	32	|	1.37%	|
|	1835008	|	28672	|	64	|	1.37%	|

### Slab type 7

|		|		|
|	:-----	|	----:	|
|	Sub slab size multiplier	|	15	|
|	Sub slab size	|	61440	|
|	Sub slabs	|	272	|
|	Header size	|	16384	|
|	Internal fragmentation	|	49152	|
|	Total overhead	|	0.39%	|

#### Serviced allocation sizes

|	Size	|	Sub size	|	Num sub	|	Virtual space fragmentation	|
|	----:	|	----:	|	----:	|	----:	|
|	60	|	61440	|		|		|
|	120	|	61440	|		|		|
|	240	|	61440	|		|		|
|	480	|	61440	|		|		|
|	960	|	61440	|		|		|
|	1920	|	61440	|		|		|
|	3840	|	61440	|		|		|
|	7680	|	61440	|		|		|
|	15360	|	61440	|		|		|
|	30720	|	61440	|		|		|
|	61440	|	61440	|	1	|		|
|	122880	|	61440	|	2	|		|
|	245760	|	61440	|	4	|		|
|	491520	|	61440	|	8	|		|
|	983040	|	61440	|	16	|		|
|	1966080	|	61440	|	32	|	5.88%	|
