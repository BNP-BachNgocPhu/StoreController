#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
static VStoreController* top; static long cyc=0; static int fail=0; static int nbeat=0;
#define R(x)  top->rootp->StoreController__DOT__##x
#define TR(x) top->rootp->StoreController__DOT__cmd_tracker__DOT__##x
static void settle(){ top->eval(); }
static void step(){ settle(); if(top->io_dma_req_valid&&top->io_dma_req_ready) nbeat++;
  top->clock=1; top->eval(); top->clock=0; top->eval(); cyc++; }
static void CHECK(const char*n,long g,long e){ printf("  %-60s got=%-8ld exp=%-8ld %s\n",n,g,e,g==e?"PASS":"*** FAIL ***"); if(g!=e) fail++; }
static void reset(){ top->reset=1; top->clock=0; top->io_cmd_valid=0; top->io_dma_req_ready=1;
  top->io_dma_resp_valid=0; top->io_completed_ready=1; for(int i=0;i<5;i++) step(); top->reset=0; step(); }
static void send(unsigned f,unsigned long long r1,unsigned long long r2,unsigned rob=0){
  top->io_cmd_bits_cmd_inst_funct=f; top->io_cmd_bits_cmd_rs1=r1; top->io_cmd_bits_cmd_rs2=r2;
  top->io_cmd_bits_rob_id_bits=rob; top->io_cmd_valid=1; settle();
  while(!top->io_cmd_ready) step(); step(); top->io_cmd_valid=0; }
static int run_idle(int m=400){ int n=0; for(;n<m;n++){ settle(); if(R(control_state)==0&&!R(_cmd_q_io_deq_valid)) break; step(); } return n; }
static unsigned long long rs2f(int rows,int cols,int la){ return ((unsigned long long)(la&0x1FFF))
  |((unsigned long long)(cols&0x7F)<<32)|((unsigned long long)(rows&0x3F)<<48); }

int main(int c,char**v){ Verilated::commandArgs(c,v); top=new VStoreController;

 printf("\n=== R1: trang thai sau reset cua o theo doi ===\n");
 reset();
 CHECK("R1 cmds_0_valid sau reset",(long)TR(cmds_0_valid),0);
 CHECK("R1 alloc_ready = 1 (o trong)",(long)R(_cmd_tracker_io_alloc_ready),1);
 CHECK("R1 io_busy = 0",(long)top->io_busy,0);
 CHECK("R1 io_completed_valid = 0",(long)top->io_completed_valid,0);

 printf("\n=== R2: vong doi mot o theo doi (rows=3 cols=8 -> 3 beat) ===\n");
 { send(0, 2ULL, 0x0000004000000000ULL|0x40ULL, 0); run_idle();   // CONFIG: stride=0x40, giu acc_scale
   nbeat=0; send(3, 0x4000ULL, rs2f(3,8,0x50), 42); run_idle();
   CHECK("R2 so beat phat ra",nbeat,3);
   CHECK("R2 bytes_left ngay sau khi phat xong",(long)TR(cmds_0_bytes_left),3);
   CHECK("R2 tag_rob_id da luu",(long)TR(cmds_0_tag_rob_id),42);
   CHECK("R2 cmds_0_valid = 1 (dang bay)",(long)TR(cmds_0_valid),1);
   CHECK("R2 alloc_ready = 0 (o dang ban)",(long)R(_cmd_tracker_io_alloc_ready),0);
   CHECK("R2 io_busy = 1 du FSM da ve IDLE",(long)top->io_busy,1);
   CHECK("R2 control_state da ve IDLE",(long)R(control_state),0);
   // tra ve tung phan hoi mot
   top->io_dma_resp_valid=1; step(); top->io_dma_resp_valid=0; settle();
   CHECK("R2 sau 1 phan hoi: bytes_left",(long)TR(cmds_0_bytes_left),2);
   CHECK("R2 sau 1 phan hoi: completed_valid",(long)top->io_completed_valid,0);
   top->io_dma_resp_valid=1; step(); step(); top->io_dma_resp_valid=0; settle();
   CHECK("R2 sau 3 phan hoi: bytes_left",(long)TR(cmds_0_bytes_left),0);
   CHECK("R2 completed_valid len 1",(long)top->io_completed_valid,1);
   CHECK("R2 completed_bits = rob_id",(long)top->io_completed_bits,42);
   step(); settle();
   CHECK("R2 sau bat tay: cmds_0_valid ve 0",(long)TR(cmds_0_valid),0);
   CHECK("R2 alloc_ready tro lai 1",(long)R(_cmd_tracker_io_alloc_ready),1);
   CHECK("R2 io_busy ve 0",(long)top->io_busy,0); }

 printf("\n=== R3: ROB chua nhan -> giu bao hieu ===\n");
 { nbeat=0; send(3, 0x5000ULL, rs2f(1,8,0x60), 33); run_idle();
   top->io_completed_ready=0;
   top->io_dma_resp_valid=1; step(); top->io_dma_resp_valid=0;
   int held=0; for(int i=0;i<8;i++){ settle(); if(top->io_completed_valid) held++; step(); }
   CHECK("R3 completed_valid duoc giu suot 8 chu ky",held,8);
   CHECK("R3 o van bi chiem (alloc_ready=0)",(long)R(_cmd_tracker_io_alloc_ready),0);
   CHECK("R3 completed_bits khong doi",(long)top->io_completed_bits,33);
   top->io_completed_ready=1; step(); settle();
   CHECK("R3 sau khi ROB nhan: o duoc giai phong",(long)R(_cmd_tracker_io_alloc_ready),1); }

 printf("\n=== R4: khoang tro giua hai lenh mvout ===\n");
 { nbeat=0; send(3, 0x6000ULL, rs2f(1,8,0x70), 1); run_idle();
   send(3, 0x7000ULL, rs2f(1,8,0x80), 2);            // lenh 2 cho san trong hang doi
   settle();
   CHECK("R4 lenh 2 chua phat beat nao",nbeat,1);
   top->io_dma_resp_valid=1; step(); top->io_dma_resp_valid=0;   // lenh 1 du phan hoi
   settle();
   int cyc_comp=(int)cyc;
   CHECK("R4 completed_valid len ngay",(long)top->io_completed_valid,1);
   step(); settle();                                  // bat tay completed -> giai phong o
   CHECK("R4 chu ky ke: alloc_ready = 1",(long)R(_cmd_tracker_io_alloc_ready),1);
   int nb0=nbeat; step(); settle();
   CHECK("R4 lenh 2 phat beat ngay chu ky do",nbeat-nb0,1);
   CHECK("R4 khoang tro giua 2 lenh (chu ky)",(int)cyc-cyc_comp,2); }

 printf("\n>>> TONG KET tb3: %s (so loi = %d)\n", fail?"CO LOI":"TAT CA PASS", fail);
 delete top; return fail!=0; }
