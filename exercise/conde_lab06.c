/**
	Author: Jeoff Nathaniel M. Conde
	Description: Exercise 07 B3L

 */

 #include<stdio.h>
 #include<stdlib.h>
 #include <string.h>

 
 int VA_SPACE_SIZE  = 65536;
 int PAGE_SIZE = 256;
 int TLB_SIZE = 16;
 int NO_OF_PTE = 256;
 
 
 // TLB data structure
 typedef struct TLBnode{
	 int pageNum;
	 int frameNumber;
	 struct TLBnode *next;
 }TLB;
 
 TLB *tlb_head = NULL;
 int tlb_count = 0;
 
 
 //initialize an empty page table
 //page table is always size 256
 void initializePageTable(int pageTable[]){
	 int i;
	 for(i=0;i<256;i+=1){
		 pageTable[i] = -1;
	 }
 }
 
 
 int searchTLB(int pageNumber){
	 TLB *current = tlb_head;
 
	 while (current != NULL){
		 if (current->pageNum == pageNumber){
			 return current->frameNumber;
		 }
 
		 current = current->next;
	 }
 
	 return -1;
 
 }
 
 
 
 
 // TLB (translation lookaside buffer) => laman niya is ung most recent na processes
 // Para din siyang page table pero ang laman niya is ung 
 // 16bits which is the most recent of the matching of the page numbers (virtual memory) - frame numbers (physical memory)
 // Mas unti pero mas mabilis
 // titingnan kung merong entry sa tlb ng matching ung page number sa frame number
 // Kapag hindi nakita dito, doon palang iccheck sa page table
 // Kapag nakita, deretso translation na
 // Kapag hindi nakita both, backing store bin
 // Pagkafetch, mauupdate ung page table and tlb tapos ilalagay na sa physical memory
 
 
 
 
 
 
 void addToTLB(int pageNumber, int frameNumber) {
	 TLB *newNode = (TLB *)malloc(sizeof(TLB));
 
	 newNode->frameNumber = frameNumber;
	 newNode->pageNum = pageNumber;
	 newNode->next = NULL;
 
	 if (tlb_count < TLB_SIZE) {
		 if (tlb_head == NULL) {
			 tlb_head = newNode;
		 } 
		 
		 else {
			 TLB *current = tlb_head;
			 while (current->next != NULL)
				 current = current->next;
			 current->next = newNode;
		 }
 
		 tlb_count++;
 
 
	 } 
	 
	 else {
		 // remove oldest
		 TLB *temp = tlb_head;
		 tlb_head = tlb_head->next;
		 free(temp);
 
		 // append new node
		 TLB *current = tlb_head;
		 while (current->next != NULL)
			 current = current->next;
		 current->next = newNode;
	 }
 }
 
 
 void clearTLB(){
	 TLB *current = tlb_head;
	 while(current != NULL){
		 TLB *temp = current;
		 current = current->next;
		 free(temp);
	 }
	 tlb_head = NULL;
	 tlb_count = 0;
 }
 
 
 
 
 
 //main
 int main(){
	 int num,i,temp,pnum,poff,val,next_free_frame=0; //Declared here are all the variables
	 FILE *fp, *bp, *fpp;				 //you need. You can add other variables
	 char physicalMemory[256][256];		 //you think are necessary.
	 int pageTable[256];
 
	 fp = fopen("addresses.txt","r"); //addresses to convert
	 bp = fopen("BACKING_STORE.bin","rb"); //backing store
 
	 initializePageTable(pageTable);
 
	 if(fp!=NULL && bp!=NULL){
		 fpp = fopen("answers.txt","w"); //you will put your answers here
 
		 // ilalagay mo ung answer dito 
		 // loop for address ccheck mo isaisa
		 // Virtual address: 16916, PageNum: 66, PageOff: 20, TLB MISS::PAGE NOT IN MEM, FAULT, LOAD FROM DISK, UPDATE PT::UPDATING TLB::Physical address: 20, Value: 0
		 // sample answer
	 
		 while(fscanf(fp, "%d", &num) == 1){
			 pnum = num / 256;    
			 poff = num & 0xFF; // 256
 
			 int pfn = searchTLB(pnum); //check in tlb
 
			 // track output message components
			 char message[200] = "";
 
			 if(pfn == -1){ // wala sa tlb
				 strcat(message, "TLB MISS::");
				 pfn = pageTable[pnum];
  
				 if(pfn == -1){ // page fault same ng sa handout
					 strcat(message, "PAGE NOT IN MEM, FAULT, LOAD FROM DISK, UPDATE PT::UPDATING TLB::");
 
					 fseek(bp, pnum * PAGE_SIZE, SEEK_SET);
					 fread(&(physicalMemory[next_free_frame][0]), PAGE_SIZE, 1, bp);
  
					 pageTable[pnum] = next_free_frame;
					 pfn = next_free_frame;
  
					 // update tlb
					 addToTLB(pnum, next_free_frame);
  
					 next_free_frame++;
  
					 if(next_free_frame >= NO_OF_PTE){
						 printf("memory full\n");
					 }
				 }
				 else{
					 strcat(message, "FOUND IN PAGE TABLE::UPDATING TLB::");
					 addToTLB(pnum, pfn); // add sa tlb if found in page table
				 }
			 }
			 else {
				 strcat(message, "TLB HIT::");
			 }
  
			 int physicalAddress = pfn * NO_OF_PTE + poff;
			 signed char value = physicalMemory[pfn][poff];
  
			 fprintf(fpp, "Virtual address: %d, PageNum: %d, PageOff: %d, %sPhysical address: %d, Value: %d\n",
					 num, pnum, poff, message, physicalAddress, value);
		 }
  
 
		 fclose(fp);
		 fclose(bp);
		 fclose(fpp);
	 }
 
 
 }
 