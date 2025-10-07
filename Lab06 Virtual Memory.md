---
title: "Virtual Memory"
author: [JAC Hermocilla]
date: "2023"
subject: "Virtual Memory"
header-left: "CMSC 125 | Operating Systems (Laboratory)"
header-center: ""
header-right: "Virtual Memory"
footer-left: "Revision: \\today "
footer-center: "\\thepage"
footer-right: "\\theauthor | ICS-UPLB"
titlepage: true
...


# Virtual Memory

## Learning Outcomes
At the end of this lab session, you should be able to:

1. explain how virtual memory and demand paging works; and
2. create a simulation of demand paging in C.

## Introduction

The *process address space* abstraction allows a process to have its own view of memory layout that is different from the actual *physical memory* layout. A process' address space typically consists of areas for logical sections of a program: *code*, *data*, *stack*, and *heap*. A process' address space is set up by the *loader* of the operating system when a program is loaded for example via the `exec()` system call in linux. This view of memory is referred to as *virtual memory*.

Memory locations in virtual memory and in physical memory are referenced using *virtual addresses* and *physical addresses* respectively. Referencing a memory location in virtual memory and physical memory is just like indexing an array, with the index (a variable or constant) as the address. Though this interpretation of an address can change if a different memory management scheme, like paging, is used. 

> *It is important to note that virtual addresses need to be translated to physical addresses because the actual data is in physical memory*. 

## Physical Memory

An example 64KB physical memory as a contiguous array of bytes is shown in Figure 1. All memory locations in this *physical address space* can be addressed using at least 16 bits.


![64KB Physical Address Space](figures/physical_address_space.png)


The following code is an example to simulate physical memory in C.

```C
// 65536 decimal, 64KB
unsigned char physicalMemory[0x10000]; 

// 258 decimal, unsigned short is 16 bits or 2 bytes, 0 to 65535
unsigned short physicalAddress = 0x0102; 

//place something in the memory location
physicalMemory[physicalAddress] = 0xFF; 

//get the value in a memory location
printf("%d\n",physicalMemory[physicalAddress]); 
``` 
    




## Virtual Memory

An example 1KB virtual memory for two processes as a contiguous array of bytes is shown in Figure 2. All memory locations in this process' *virtual address space* can be addressed using at least 10 bits.

![Two processes with 1KB Virtual Address Space](figures/virtual_address_space.png)


The following code is an example to simulate virtual memory in C. Note the variables for 
the logical sections of the program.

```C
// 1KB (1024 bytes) address space
unsigned char processMemory[0x0400]; 

// sections in the process address space
const unsigned short code  = 0x0000; //page 0
const unsigned short data  = 0x0100; //page 1
const unsigned short heap  = 0x0200; //page 2
const unsigned short stack = 0x0300; //page 3

//memory location in virtual memory (contiguous)
//we use unsigned short (2 bytes) even if only 10 bits will 
//be needed because char is not enough
unsigned short virtualAddress = 0x0102;

//place something in the memory location
processMemory[virtualAddress] = 0x1A; 

//get the value in a memory location
printf("%d\n",processMemory[virtualAddress]); 
``` 



## Paging

When using paging, the virtual address space of a process is divided into fixed-sized chunks called *virtual pages* each identified by *Virtual Page Number (VPN)*. In Figure 3 below, the virtual address space of Process 0, from 0 to 1023 (0x03FF), is divided into four pages of 256 bytes. These pages will mapped to *physical frames* in the physical address space each identified by a *Physical Frame Number (PFN)*. The mapping is stored in a **per process** *page table*, referenced by a *Page Table Base Register (PTBR)*. The page table is placed in the physical memory. Thus memory references in a process *will require two steps, first to locate the page table and the second is the actual fetch*. Figure 3 shows a mapping of virtual pages to physical frames.

> *It is important to note that the virtual pages when mapped to physcial frames need not be contiguous in the physical memory even if the pages are contiguous in virtual memory.*



![Mapping virtual pages to physical frames on the page table of a process.](figures/translate.png)

Unlike in without paging where the virtual address is just treated as an index in the virtual memory, with paging the virtual address is now composed of two parts: *VPN* and the *Offset* (Figure 4). 

In the example above, the 10-bit virtual address will be encoded with the leftmost 2 bits for the VPN and the remaining 8 bits for the offset to reflect the 256-byte (2^8) page. Thus there are four possible pages with starting addresses at 0x0000, 0x0100, 0x0200, and 0x0300 in virtual memory. 

![Virtual memory addresses with Paging](figures/virtual_address_paging.png)

## Address Translation

As mentioned in the Introduction, a virtual address needs to be translated to physical address. At this point in the discussion, we assume that all the virtual pages are mapped to physical frames (i.e. there is enough memory thus the page table is properly set up as shown in Figure 3).
 
To translate a virtual address to physical address:

1. Given the virtual address, extract the VPN and offset.
2. Use the VPN to index the page table to get the PFN.
3. Get the starting physical address of the physical frame by multiplying the PFN with FRAME_SIZE.
4. Add the offset(in step 1) to the address in step 4 to get final physical address.  

Below are some example code to show how this can be done programmatically in C.

```C
//paging parameters
#define PAGE_SIZE    0x0100     //256 bytes per page
#define FRAME_SIZE   PAGE_SIZE
#define FRAME_COUNT  0x0100     //256 frames

//for extracting page number and offset
#define VPN_MASK     0xFF00   //or 0x0300 
#define VPN_SHIFT    0x0008
#define OFFSET_MASK  0x00FF

//physical memory is now a 2D array for easy access
unsigned char physicalMemory[FRAME_COUNT][FRAME_SIZE];

//assume page table is in first frame of physical memory
unsigned short *pageTable = &physicalMemory[0];

//setup of the page table (Figure 3)
pageTable[0] = 0x0005; 
pageTable[1] = 0x0004;
pageTable[2] = 0x0009;
pageTable[3] = 0x0008

//memory location access in virtual memory with paging
//we use short (2 bytes) even if only 10 bits will 
//be needed because char is not enough
unsigned short virtualAddress = 0x0102;


//placeholder for the VPN, PFN, and offset
unsigned char vpn;
unsigned char pfn;
unsigned char offset;

//extract the components
vpn = (virtualAddress & VPN_MASK) >> VPN_SHIFT;
offset = (virtualAddress & OFFSET_MASK); 

//look up pfn for vpn in the page table
pfn = pageTable[vpn];

//the location on physical memory if 1D access
unsigned short physicalAddress;

// this should give 0x0402
physicalAddress = pfn * FRAME_SIZE + offset;

//set and retrieve 2D access
physicalMemory[pfn][offset] = 0xFF;
printf("%d\n",physicalMemory[pfn][offset]) ;

```

## Translation Lookaside Buffer 

Translation Lookaside Buffer (TLB) is a hardware component, basically a high-speed cache, to speed up the retrieval of PFN during address translation. As mentioned earlier, the page table is stored in the physical memory which will require two physical memory accesses to translate a virtual address. If the PFN is already in the the TLB (*TLB Hit*), the MMU can compute the physical address without consulting the page table (Figure 5).

In case the PFN is not in the TLB (*TLB Miss*), the MMU will need to access the page table from the physical memory to get the PFN and store it in the TLB for future references.


![Translation Lookaside Buffer can save 1 memory access](figures/tlb.png)

We can simulate a TLB using a linked list with the following node structure. This is not ideal way because 
a linear search needs to be performed but at least you get to practice programming linked lists.  

```C
typedef struct TLBnode{
	int vpn;
	int pfn;
   int asid; //see next section
	struct TLBnode *next;
}TLB;

TLB *tlb_head = NULL;

//returns -1 or the pfn if present
short tlbLookup(unsigned short vpn){
   //insert code to search the linked list
}

void tlbAdd(int vpn, int pfn, int asid){
   //insert code to add mode
}

```



## Demand Paging

So far it is assumed that the physical memory(size is 64KB) is larger than the virtual memory(size is 1KB). What if size of the physical memory is reduced to 1KB only and we want to run two processes? Can we do this?

This can be achieved if we consider the secondary storage (e.g. the disk) as an extension of virtual memory.
Pages in a process' address space that are not currently used can be stored to the backing store/swap space. When a virtual address whose page is not in physical memory is referenced, a *Page Fault* occurs and it must be handled to load the page to physical memory (Figure 6).

To determine which physical frame a virtual page from the backing store will be placed, the OS maintains a *free frame list* and a reference to the *next free frame*. This *next free frame* will also be used in the page table entry

Note the use of the *Inverted Page Table (IPT)* structure. In this structure, PFN serves as the index to the page table and all PFNs have an entry. The VPN is searched linearly from topmost row. The *Address Space Identifier (ASID)* column indicates which process uses the physical frame.  In the figure, PFN 0 is reserved for the IPT (K for kernel). Rows with `-1` entries are *invalid* pages.

![Demand Paging with a Page Fault](figures/demand_paging.png)

The faulting instruction is restarted once the page has been loaded (Figure 7).


![Handling a Page Fault](figures/demand_paging_after_fault.png)

Example code to simulate demand paging

```C
//paging parameters
#define PAGE_SIZE    0x0100     //256 bytes per page
#define FRAME_SIZE   PAGE_SIZE
#define FRAME_COUNT  0x0004     //4 frames

//for extracting page number and offset
#define VPN_MASK     0xFF00   //or 0x0300 
#define VPN_SHIFT    0x0008
#define OFFSET_MASK  0x00FF

//physical memory is now a 2D array for easy access
unsigned char physicalMemory[FRAME_COUNT][FRAME_SIZE];

//assume page table is in first frame of physical memory
unsigned short *invertedPageTable = &physicalMemory[0];

//page table entry for inverted page table
struct _pte{
   int vpn;
   int asid;
};

invertedPageTable[0].vpn = -2; //K 
invertedPageTable[0].asid = -2; //K 

invertedPageTable[1].vpn = 0;    //used by process 0, VPN 0
invertedPageTable[1].asid = 0; 

invertedPageTable[2].vpn = 0;    //used by process 1. VPN 0
invertedPageTable[2].asid = 1;

invertedPageTable[3].vpn = -1;   //unused
invertedPageTable[3].asid = -1; 

// returns -1 or pfn is present
short invertedPageTableLookup(unsigned short vpn){
   //inssert code to search
}


//next free frame
unsigned short nextFreeFrame = 3; //PFN 3 is unused 


//memory location access in virtual memory with paging by process 1
//we use short (2 bytes) even if only 10 bits will 
//be needed because char is not enough
unsigned short virtualAddress = 0x0102;


//placeholder for the VPN, PFN, and offset
unsigned char vpn;
unsigned char pfn;
unsigned char offset;

//extract the components
vpn = (virtualAddress & VPN_MASK) >> VPN_SHIFT;
offset = (virtualAddress & OFFSET_MASK); 

//look up first from TLB


//handling page fault
restart:
pfn = tlbLookup(vpn)
if (pfn == -1){
   //page not in tlb,look up pfn for vpn in the page table
   pfn = invertedPageTableLookup[vpn];
   if (pfn == -1){
      //page is not in page table
      //read the page from backing store to physical memory
      fseek(fp,vpn * PAGE_SIZE, SEEK_SET)
      fread(&(physicalMemory[nextFreeFrame][0]),PAGE_SIZE,1,fp);


      //update the page table
      invertedPageTable[nextFreeFrame].vpn = vpn;  
      invertedPageTable[nextreeFrame].asid = 1; 

      //update the tlb
      tlbAdd(vpn, nextFreeFrame, asid);

      nextFreeFrame++;

      if (nextFreeFrame >= FRAME_COUNT){
         //implement some page replacement algorithm 
      }

      goto restart;
      
   }
}

//the location on physical memory if 1D access
unsigned short physicalAddress;

//what do you think is the physical address?
physicalAddress = pfn * FRAME_SIZE + offset;

//set and retrieve 2D access
physicalMemory[pfn][offset] = 0xFF;
printf("%d\n",physicalMemory[pfn][offset]) ;

```
## References
[1] Silberschatz, A., Galvin, P. B., & Gagne, G. (n.d.). Virtual Memory. In Operating System Concepts (9th ed., pp. 397-461). John Wiley & Sons, Inc.


## Acknowledgment

This material builds on top of the contributions by former CMSC 125 instructors: Joman Encinas, Chris Templado, Betel de Robles, Zenith Arnejo, Berna Pelaez 


## License

This document is licensed under [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
