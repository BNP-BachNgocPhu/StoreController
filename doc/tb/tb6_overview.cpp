#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
static VStoreController* top; static int fail=0;
static int nbeat=0, sumlen=0, n_acc=0, n_spad=0;
#define R(x) top->rootp->StoreController__DOT__##x
static void settle(){ top->eval(); }
static void step(){ settle();
  if(top->io_dma_req_valid&&top->io_dma_req_ready){ nbeat++; sumlen+=top->io_dma_req_bits_len;
    if(top->io_dma_req_bits_laddr_is_acc_addr) n_acc++; else n_spad++; }
  top->clock=1; top->eval(); top->clock=0; top->eval(); }
static void CHECK(const char*n,long g,long e){ printf("  %-56s got=%-8ld exp=%-8ld %s\n",n,g,e,g==e?"PASS":"*** FAIL ***"); if(g!=e) fail++; }
static void reset(){ top->reset=1; top->clock=0; top->io_cmd_valid=0; top->io_dma_req_ready=1;
  top->io_dma_resp_valid=0; top->io_completed_ready=1; for(int i=0;i<5;i++) step(); top->reset=0; step(); }
static void send(unsigned f,unsigned long long r1,unsigned long long r2,unsigned rob=0){
  top->io_cmd_bits_cmd_inst_funct=f; top->io_cmd_bits_cmd_rs1=r1; top->io_cmd_bits_cmd_rs2=r2;
  top->io_cmd_bits_rob_id_bits=rob; top->io_cmd_valid=1; settle();
  while(!top->io_cmd_ready) step(); step(); top->io_cmd_valid=0; }
static int run_idle(int m=2000){ int n=0; for(;n<m;n++){ settle(); if(R(control_state)==0&&!R(_cmd_q_io_deq_valid)) break; step(); } return n; }
static void drain(int n){ for(int i=0;i<n;i++){ top->io_dma_resp_valid=1; step(); } top->io_dma_resp_valid=0; step(); step(); }
static unsigned long long rs2f(int rows,int cols,int la,int acc){ return ((unsigned long long)(la&0x1FFF))
  |((unsigned long long)(cols&0x7F)<<32)|((unsigned long long)(rows&0x3F)<<48)|((unsigned long long)(acc&1)<<31); }

int main(int c,char**v){ Verilated::commandArgs(c,v); top=new VStoreController; reset();
 send(0, 2ULL, 0xFFFFFFFF00000100ULL, 0); run_idle();     // CONFIG stride=0x100

 printf("\n=== M1: lenh CO LON NHAT ma truong bit cho phep (rows=63, cols=127) ===\n");
 { nbeat=0; sumlen=0;
   send(3, 0x10000ULL, rs2f(63,127,0,0), 1); run_idle();
   CHECK("M1 blocks = ceil(127/32)",(long)((127+31)/32),4);
   CHECK("M1 tong so beat = rows x blocks",nbeat,63*4);
   CHECK("M1 tong so phan tu chuyen = rows x cols",sumlen,63*127);
   CHECK("M1 tracker bytes_left",(long)top->rootp->StoreController__DOT__cmd_tracker__DOT__cmds_0_bytes_left,63*4);
   drain(63*4); }

 printf("\n=== M2: rs2[31] chon NGUON du lieu (scratchpad hay accumulator) ===\n");
 { nbeat=0; n_acc=0; n_spad=0;
   send(3, 0x20000ULL, rs2f(4,8,0x10,0), 2); run_idle();   // rs2[31]=0
   CHECK("M2a rs2[31]=0 -> is_acc_addr=0 o tat ca beat",n_spad,4);
   CHECK("M2a khong beat nao co is_acc_addr=1",n_acc,0);
   drain(4);
   nbeat=0; n_acc=0; n_spad=0;
   send(3, 0x30000ULL, rs2f(4,8,0x10,1), 3); run_idle();   // rs2[31]=1
   CHECK("M2b rs2[31]=1 -> is_acc_addr=1 o tat ca beat",n_acc,4);
   CHECK("M2b khong beat nao co is_acc_addr=0",n_spad,0);
   drain(4); }

 printf("\n=== M3: is_acc_addr bi EP len 1 khi pooling vuot bien (khong phai chon nguon) ===\n");
 { unsigned long long r1 = 2ULL|(1ULL<<4)|(2ULL<<6)|(1ULL<<8)|(1ULL<<10)
                          |(4ULL<<24)|(2ULL<<32)|(2ULL<<40)|(4ULL<<48)|(4ULL<<56);
   send(0, r1, 0xFFFFFFFF00000010ULL, 0); run_idle();
   nbeat=0; n_acc=0; n_spad=0;
   send(3, 0x40000ULL, rs2f(1,8,0x50,0), 4); run_idle();   // rs2[31]=0 nhung co padding
   CHECK("M3 rs2[31]=0 nhung van co beat is_acc_addr=1 (dia chi rac)",n_acc,7);
   CHECK("M3 so beat is_acc_addr=0 (dia chi that)",n_spad,16-7);
   drain(16); }

 printf("\n>>> TONG KET tb6: %s (so loi = %d)\n", fail?"CO LOI":"TAT CA PASS", fail);
 delete top; return fail!=0; }
