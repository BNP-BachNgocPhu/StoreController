#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
static VStoreController* top; static long cyc=0; static int fail=0; static int nbeat=0;
static int s11=0,s12=0,s13=0,s14=0;
#define R(x)  top->rootp->StoreController__DOT__##x
static void settle(){ top->eval(); }
static void step(){ settle(); if(top->io_dma_req_valid&&top->io_dma_req_ready) nbeat++;
  s11+=top->io_counter_event_signal_11; s12+=top->io_counter_event_signal_12;
  s13+=top->io_counter_event_signal_13; s14+=top->io_counter_event_signal_14;
  top->clock=1; top->eval(); top->clock=0; top->eval(); cyc++; }
static void CHECK(const char*n,long g,long e){ printf("  %-62s got=%-8ld exp=%-8ld %s\n",n,g,e,g==e?"PASS":"*** FAIL ***"); if(g!=e) fail++; }
static void reset(){ top->reset=1; top->clock=0; top->io_cmd_valid=0; top->io_dma_req_ready=1;
  top->io_dma_resp_valid=0; top->io_completed_ready=1; for(int i=0;i<5;i++) step(); top->reset=0; step(); }
static void send(unsigned f,unsigned long long r1,unsigned long long r2,unsigned rob=0){
  top->io_cmd_bits_cmd_inst_funct=f; top->io_cmd_bits_cmd_rs1=r1; top->io_cmd_bits_cmd_rs2=r2;
  top->io_cmd_bits_rob_id_bits=rob; top->io_cmd_valid=1; settle();
  while(!top->io_cmd_ready) step(); step(); top->io_cmd_valid=0; }
static int run_idle(int m=400){ int n=0; for(;n<m;n++){ settle(); if(R(control_state)==0&&!R(_cmd_q_io_deq_valid)) break; step(); } return n; }
static void drain(int n){ for(int i=0;i<n;i++){ top->io_dma_resp_valid=1; step(); } top->io_dma_resp_valid=0; step(); step(); }
static unsigned long long rs2f(int rows,int cols,int la,int rfar=0){ return ((unsigned long long)(la&0x1FFF))
  |((unsigned long long)(cols&0x7F)<<32)|((unsigned long long)(rows&0x3F)<<48)|((unsigned long long)(rfar&1)<<29); }

int main(int c,char**v){ Verilated::commandArgs(c,v); top=new VStoreController; reset();

 printf("\n=== P1: signal_11 dem chu ky ket o trang thai 01 (nghen beat DAU) ===\n");
 { send(0, 2ULL, 0xFFFFFFFF00000040ULL, 0); run_idle();     // CONFIG stride=0x40
   top->io_dma_req_ready=0;                                  // nghen ngay tu dau
   s11=0; s12=0; s14=0; nbeat=0;
   send(3, 0x1000ULL, rs2f(2,8,0x10), 1);
   for(int i=0;i<7;i++) step();                              // 7 chu ky bi nghen
   settle();
   CHECK("P1 control_state = 01 khi nghen beat dau",(long)R(control_state),1);
   CHECK("P1 khong beat nao duoc phat",nbeat,0);
   CHECK("P1 signal_11 dem so chu ky o trang thai 01 (bo chu ky dau o IDLE)",s11,6);
   CHECK("P1 signal_14 = signal_11 + 1 (chu ky dau van o IDLE)",s14,s11+1);
   CHECK("P1 signal_12 = 0 (chua vao pha quet)",s12,0);
   CHECK("P1 signal_14 dem chu ky bi DMA chan",s14,7);
   top->io_dma_req_ready=1; s12=0; run_idle();
   CHECK("P1 sau khi het nghen, phat du 2 beat",nbeat,2);
   CHECK("P1 signal_12 > 0 (da vao pha quet)",s12>0,1);
   drain(2); }

 printf("\n=== P2: signal_12 dem chu ky pha quet (trang thai 10/11) ===\n");
 { s11=0; s12=0; nbeat=0;
   send(3, 0x2000ULL, rs2f(6,8,0x20), 2); int n=run_idle();
   CHECK("P2 so beat",nbeat,6);
   CHECK("P2 so chu ky FSM chiem giu",(long)n,6);
   CHECK("P2 signal_12 = so chu ky o pha quet = N-1",s12,5);
   CHECK("P2 signal_11 = 0 (khong nghen)",s11,0);
   drain(6); }

 printf("\n=== P3: signal_13 phan anh cau hinh pooling ===\n");
 { settle(); CHECK("P3 signal_13 = 0 khi khong pooling",(long)top->io_counter_event_signal_13,0);
   unsigned long long r1 = 2ULL | (1ULL<<4) | (2ULL<<6) | (2ULL<<32) | (2ULL<<40) | (4ULL<<48) | (4ULL<<56) | (4ULL<<24);
   send(0, r1, 0xFFFFFFFF00000010ULL, 0); run_idle(); settle();
   CHECK("P3 pool_stride sau cau hinh",(long)R(pool_stride),1);
   CHECK("P3 signal_13 = 1 khi da bat pooling",(long)top->io_counter_event_signal_13,1);
   unsigned long long r0 = 2ULL;                          // tat pooling
   send(0, r0, 0xFFFFFFFF00000010ULL, 0); run_idle(); settle();
   CHECK("P3 signal_13 tro ve 0 khi tat pooling",(long)top->io_counter_event_signal_13,0); }

 printf("\n=== P4: lenh funct=0 nhung rs1[1:0]=1 -> BI XU LY NHU MVOUT (khong assertion nao chan) ===\n");
 { nbeat=0;
   unsigned long long bad_rs1 = 1ULL;                     // rs1[1:0] = 1, KHONG phai 2
   long stride_truoc = (long)R(stride);
   send(0, bad_rs1, rs2f(2,8,0x30), 9);
   int n=run_idle();
   settle();
   CHECK("P4 stride KHONG bi thay doi (khong duoc coi la lenh cau hinh)",(long)R(stride),stride_truoc);
   CHECK("P4 lenh sinh ra beat DMA (bi coi la mvout)",nbeat,2);
   CHECK("P4 FSM da chay qua pha quet",(long)n>0,1);
   drain(2); }

 printf("\n>>> TONG KET tb4: %s (so loi = %d)\n", fail?"CO LOI":"TAT CA PASS", fail);
 delete top; return fail!=0; }
