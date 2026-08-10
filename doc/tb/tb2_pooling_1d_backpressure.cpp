#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
#include <vector>
static VStoreController* top; static long cyc = 0; static int fail = 0;
#define R(x)  top->rootp->StoreController__DOT__##x
#define TR(x) top->rootp->StoreController__DOT__cmd_tracker__DOT__##x

struct Beat { int cyc, state; unsigned long long vaddr; unsigned laddr; int len, block, pool_en, store_en, acc, accum, rfar, gbit; };
static std::vector<Beat> B;
static void settle(){ top->eval(); }
static void step(){
  settle();
  if (top->io_dma_req_valid && top->io_dma_req_ready)
    B.push_back({(int)cyc,(int)R(control_state),top->io_dma_req_bits_vaddr,top->io_dma_req_bits_laddr_data,
                 top->io_dma_req_bits_len,top->io_dma_req_bits_block,top->io_dma_req_bits_pool_en,
                 top->io_dma_req_bits_store_en,top->io_dma_req_bits_laddr_is_acc_addr,
                 top->io_dma_req_bits_laddr_accumulate,top->io_dma_req_bits_laddr_read_full_acc_row,
                 top->io_dma_req_bits_laddr_garbage_bit});
  top->clock=1; top->eval(); top->clock=0; top->eval(); cyc++;
}
static void CHECK(const char* n, long g, long e){
  printf("  %-58s got=%-10ld exp=%-10ld %s\n",n,g,e,g==e?"PASS":"*** FAIL ***"); if(g!=e) fail++;
}
static void reset(){ top->reset=1; top->clock=0; top->io_cmd_valid=0; top->io_dma_req_ready=1;
  top->io_dma_resp_valid=0; top->io_completed_ready=1; for(int i=0;i<5;i++) step(); top->reset=0; step(); }
static void send(unsigned f, unsigned long long r1, unsigned long long r2, unsigned rob=0){
  top->io_cmd_bits_cmd_inst_funct=f; top->io_cmd_bits_cmd_rs1=r1; top->io_cmd_bits_cmd_rs2=r2;
  top->io_cmd_bits_rob_id_bits=rob; top->io_cmd_valid=1; settle();
  while(!top->io_cmd_ready) step(); step(); top->io_cmd_valid=0; }
static int run_idle(int maxc=600){ int n=0; for(;n<maxc;n++){ settle();
  if(R(control_state)==0 && !R(_cmd_q_io_deq_valid)) break; step(); } return n; }
static void drain(int n){ for(int i=0;i<n;i++){ top->io_dma_resp_valid=1; step(); } top->io_dma_resp_valid=0; step(); step(); }
static unsigned long long mk_rs2(int rows,int cols,int laddr,int acc=0){
  return ((unsigned long long)(laddr&0x1FFF)) | ((unsigned long long)(cols&0x7F)<<32)
       | ((unsigned long long)(rows&0x3F)<<48) | ((unsigned long long)(acc&1)<<31); }
struct Cfg{int act=0,ps=0,sz=0,up=0,lp=0,od=0,por=0,poc=0,oro=0,oco=0;};
static unsigned long long mk_cfg_rs1(Cfg c){
  unsigned long long v=2; v|=(unsigned long long)(c.act&3)<<2; v|=(unsigned long long)(c.ps&3)<<4;
  v|=(unsigned long long)(c.sz&3)<<6; v|=(unsigned long long)(c.up&3)<<8; v|=(unsigned long long)(c.lp&3)<<10;
  v|=(unsigned long long)(c.od&0xFF)<<24; v|=(unsigned long long)(c.por&0xFF)<<32;
  v|=(unsigned long long)(c.poc&0xFF)<<40; v|=(unsigned long long)(c.oro&0xFF)<<48;
  v|=(unsigned long long)(c.oco&0xFF)<<56; return v; }
static unsigned long long mk_cfg_rs2(unsigned stride){ return stride | 0xFFFFFFFF00000000ULL; }

int main(int argc,char**argv){ Verilated::commandArgs(argc,argv); top=new VStoreController; reset();

 printf("\n=== T5: POOLING  ps=1 size=2 porows=2 pocols=2 orows=4 ocols=4 out_dim=4 stride=0x10 ===\n");
 { Cfg c; c.ps=1;c.sz=2;c.od=4;c.por=2;c.poc=2;c.oro=4;c.oco=4;
   send(0, mk_cfg_rs1(c), mk_cfg_rs2(0x10)); run_idle();
   CHECK("T5 pool_stride",(long)R(pool_stride),1); CHECK("T5 pool_size",(long)R(pool_size),2);
   CHECK("T5 pool_porows",(long)R(pool_porows),2); CHECK("T5 pool_ocols",(long)R(pool_ocols),4);
   B.clear(); send(3, 0x8000ULL, mk_rs2(1,8,0x200), 9); int n=run_idle();
   CHECK("T5 so beat = porows*pocols*size^2",(long)B.size(),16);
   CHECK("T5 so chu ky FSM",(long)n,16);
   CHECK("T5 tracker bytes_left",(long)TR(cmds_0_bytes_left),16);
   int ok_l=1, ok_v=1, ok_pe=1, ok_se=1;
   for(int i=0;i<16;i++){ int po=i/8, pc=(i/4)%2, wr=(i/2)%2, wc=i%2;
     unsigned exp_l = 0x200 + (po*1+wr)*4 + (pc*1+wc);
     unsigned long long exp_v = 0x8000ULL + (unsigned long long)(po*4+pc)*0x10;
     if(B[i].laddr!=exp_l) { ok_l=0; printf("    beat%-2d laddr got=%u exp=%u\n",i,B[i].laddr,exp_l);}
     if(B[i].vaddr!=exp_v) { ok_v=0; printf("    beat%-2d vaddr got=%llx exp=%llx\n",i,B[i].vaddr,exp_v);}
     if(B[i].pool_en != ((wr||wc)?1:0)) ok_pe=0;
     if(B[i].store_en != ((wr==1&&wc==1)?1:0)) ok_se=0; }
   CHECK("T5 laddr dung cong thuc base+orow*ocols+ocol (16/16)",ok_l,1);
   CHECK("T5 vaddr dung cong thuc base+(porow*out_dim+pocol)*stride",ok_v,1);
   CHECK("T5 pool_en = 0 chi tai phan tu dau cua so",ok_pe,1);
   CHECK("T5 store_en = 1 chi tai phan tu cuoi cua so",ok_se,1);
   CHECK("T5 thu tu long: porow>pocol>wrow>wcol (beat cuoi)",(long)B[15].laddr,0x200+(1+1)*4+(1+1));
   drain(16); }

 printf("\n=== T6: POOLING co dem  upad=1 lpad=1 -> beat dau phai la dia chi RAC ===\n");
 { Cfg c; c.ps=1;c.sz=2;c.up=1;c.lp=1;c.od=4;c.por=2;c.poc=2;c.oro=4;c.oco=4;
   send(0, mk_cfg_rs1(c), mk_cfg_rs2(0x10)); run_idle();
   CHECK("T6 pool_upad",(long)R(pool_upad),1); CHECK("T6 pool_lpad",(long)R(pool_lpad),1);
   B.clear(); send(3, 0x9000ULL, mk_rs2(1,8,0x300), 11); run_idle();
   CHECK("T6 beat0 laddr_data = 0x1FFF (rac)",(long)B[0].laddr,0x1FFF);
   CHECK("T6 beat0 is_acc_addr bi ep len 1",(long)B[0].acc,1);
   CHECK("T6 beat0 accumulate bi ep len 1",(long)B[0].accum,1);
   CHECK("T6 beat0 read_full_acc_row bi ep len 1",(long)B[0].rfar,1);
   CHECK("T6 beat0 garbage_bit bi ep len 1",(long)B[0].gbit,1);
   CHECK("T6 beat3 (wrow=1,wcol=1) la dia chi that",(long)B[3].laddr,0x300+0*4+0);
   int ngarb=0; for(auto&b:B) if(b.laddr==0x1FFF) ngarb++;
   CHECK("T6 tong so beat roi vao vung dem",ngarb,7);
   drain(16); }

 printf("\n=== T7: CHE DO 1-D  size=1 ps=0 orows=2 ocols=3 out_dim=8 stride=0x10 ===\n");
 { Cfg c; c.ps=0;c.sz=1;c.od=8;c.oro=2;c.oco=3;
   send(0, mk_cfg_rs1(c), mk_cfg_rs2(0x10)); run_idle();
   CHECK("T7 pool_stride = 0",(long)R(pool_stride),0); CHECK("T7 pool_size = 1",(long)R(pool_size),1);
   B.clear(); send(3, 0xA000ULL, mk_rs2(1,8,0x400), 13); int n=run_idle();
   CHECK("T7 so beat = orows*ocols",(long)B.size(),6);
   CHECK("T7 so chu ky FSM",(long)n,6);
   CHECK("T7 tracker bytes_left",(long)TR(cmds_0_bytes_left),6);
   int ok_l=1, ok_v=1;
   for(int i=0;i<6;i++){ int po=i/3, pc=i%3;
     if(B[i].laddr != (unsigned)(0x400+i)) {ok_l=0; printf("    beat%d laddr=%u exp=%d\n",i,B[i].laddr,0x400+i);}
     unsigned long long ev = 0xA000ULL + (unsigned long long)(po*8+pc)*0x10;
     if(B[i].vaddr != ev) {ok_v=0; printf("    beat%d vaddr=%llx exp=%llx\n",i,B[i].vaddr,ev);} }
   CHECK("T7 laddr tang tuyen tinh (base + row_counter)",ok_l,1);
   CHECK("T7 vaddr rai theo luoi 2 chieu (porow*out_dim+pocol)*stride",ok_v,1);
   CHECK("T7 pool_en luon = 0",(long)B[0].pool_en,0);
   drain(6); }

 printf("\n=== T8: TAI NGUOC  giu io_dma_req_ready = 0 giua chung ===\n");
 { Cfg c; send(0, mk_cfg_rs1(c), mk_cfg_rs2(0x20)); run_idle();
   B.clear(); send(3, 0xB000ULL, mk_rs2(4,8,0x500), 15);
   settle(); int stall=0;
   for(int i=0;i<3;i++) step();            // vai beat dau
   int nb = B.size();
   top->io_dma_req_ready=0;
   int row0=R(row_counter);
   unsigned long long v0=top->io_dma_req_bits_vaddr;
   for(int i=0;i<10;i++){ settle(); if(top->io_dma_req_valid && !top->io_dma_req_ready) stall++; step(); }
   settle();
   CHECK("T8 khong sinh them beat nao khi nghen",(long)B.size(),nb);
   CHECK("T8 row_counter dong bang",(long)R(row_counter),row0);
   CHECK("T8 vaddr giu nguyen (payload bat bien)",(long)top->io_dma_req_bits_vaddr,(long)v0);
   CHECK("T8 signal_14 dem du 10 chu ky nghen",stall,10);
   CHECK("T8 signal_14 = valid & ~ready",(long)top->io_counter_event_signal_14,1);
   top->io_dma_req_ready=1; int n=run_idle();
   CHECK("T8 quet tiep tuc dung cho, tong beat = rows*blocks",(long)B.size(),4);
   (void)n; drain(4); }

 printf("\n=== T9: NOI TIEP HOA  2 lenh mvout lien tiep ===\n");
 { B.clear();
   send(3, 0xC000ULL, mk_rs2(2,8,0x600), 20);
   send(3, 0xD000ULL, mk_rs2(2,8,0x700), 21);       // lenh 2 vao hang doi ngay
   int n=0; for(;n<40;n++){ settle(); if(B.size()>=2) break; step(); }
   settle();
   CHECK("T9 lenh 1 phat du 2 beat",(long)B.size(),2);
   int blocked=0; for(int i=0;i<10;i++){ settle(); if(!top->io_dma_req_valid) blocked++; step(); }
   CHECK("T9 lenh 2 bi chan (khong phat beat nao) khi lenh 1 chua xong",blocked,10);
   CHECK("T9 alloc_ready = 0 (o theo doi dang ban)",(long)R(_cmd_tracker_io_alloc_ready),0);
   CHECK("T9 FSM dung yen tai IDLE",(long)R(control_state),0);
   drain(2);                                        // lenh 1 hoan tat
   int n2=run_idle();
   CHECK("T9 sau khi lenh 1 hoan tat, lenh 2 chay va phat du beat",(long)B.size(),4);
   (void)n2; drain(2); }

 printf("\n>>> TONG KET tb2: %s (so loi = %d)\n", fail?"CO LOI":"TAT CA PASS", fail);
 delete top; return fail!=0; }
