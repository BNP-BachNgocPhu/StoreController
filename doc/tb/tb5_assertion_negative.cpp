#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
static VStoreController* top; 
#define R(x) top->rootp->StoreController__DOT__##x
static void step(){ top->eval(); top->clock=1; top->eval(); top->clock=0; top->eval(); }
int main(int c,char**v){ Verilated::commandArgs(c,v); top=new VStoreController;
 top->reset=1; top->clock=0; top->io_cmd_valid=0; top->io_dma_req_ready=1;
 top->io_dma_resp_valid=0; top->io_completed_ready=1;
 for(int i=0;i<5;i++) step(); top->reset=0; step();
 // cols=40 -> blocks=2 (block-mvout), rs2[29]=1 (read_full_acc_row)
 unsigned long long rs2 = 0x10ULL | (40ULL<<32) | (2ULL<<48) | (1ULL<<29);
 top->io_cmd_bits_cmd_inst_funct=3; top->io_cmd_bits_cmd_rs1=0x1000ULL;
 top->io_cmd_bits_cmd_rs2=rs2; top->io_cmd_bits_rob_id_bits=1; top->io_cmd_valid=1;
 top->eval(); while(!top->io_cmd_ready) step(); step(); top->io_cmd_valid=0;
 printf("Da phat lenh block-mvout (cols=40 -> blocks=2) kem read_full_acc_row=1\n");
 printf("Ky vong: assertion StoreController.sv:249-253 phai NO tai beat dau tien\n");
 for(int i=0;i<10;i++) step();
 printf("*** KHONG CO ASSERTION NAO NO -> KHONG DUNG NHU MO TA ***\n");
 return 0; }
