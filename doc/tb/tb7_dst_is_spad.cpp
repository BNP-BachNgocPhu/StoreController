#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
#include <vector>
static VStoreController* top; static int fail=0;
#define R(x) top->rootp->StoreController__DOT__##x
struct B{unsigned long long va;unsigned la;int len,blk,dest,pe,se;};
static std::vector<B> bs;
static void settle(){top->eval();}
static void step(){settle();
  if(top->io_dma_req_valid&&top->io_dma_req_ready)
    bs.push_back({top->io_dma_req_bits_vaddr,top->io_dma_req_bits_laddr_data,top->io_dma_req_bits_len,
                  top->io_dma_req_bits_block,top->io_dma_req_bits_dest,top->io_dma_req_bits_pool_en,
                  top->io_dma_req_bits_store_en});
  top->clock=1;top->eval();top->clock=0;top->eval();}
static void CHK(const char*n,long g,long e){printf("  %-58s got=%-12ld exp=%-12ld %s\n",n,g,e,g==e?"PASS":"*** FAIL ***");if(g!=e)fail++;}
static void reset(){top->reset=1;top->clock=0;top->io_cmd_valid=0;top->io_dma_req_ready=1;
  top->io_dma_resp_valid=0;top->io_completed_ready=1;for(int i=0;i<5;i++)step();top->reset=0;step();}
static void send(unsigned f,unsigned long long r1,unsigned long long r2){
  top->io_cmd_bits_cmd_inst_funct=f;top->io_cmd_bits_cmd_rs1=r1;top->io_cmd_bits_cmd_rs2=r2;
  top->io_cmd_valid=1;settle();while(!top->io_cmd_ready)step();step();top->io_cmd_valid=0;}
static int idle(int m=600){int n=0;for(;n<m;n++){settle();if(R(control_state)==0&&!R(_cmd_q_io_deq_valid))break;step();}return n;}
static void drain(int n){for(int i=0;i<n;i++){top->io_dma_resp_valid=1;step();}top->io_dma_resp_valid=0;step();step();}
static unsigned long long rs2f(int rows,int cols,int la){return ((unsigned long long)(la&0x1FFF))
  |((unsigned long long)(cols&0x7F)<<32)|((unsigned long long)(rows&0x3F)<<48);}

int main(int c,char**v){Verilated::commandArgs(c,v);top=new VStoreController;reset();
 // CONFIG: stride=0x100, khong pooling
 send(0, 2ULL, 0xFFFFFFFF00000100ULL); idle();

 printf("\n=== T1: funct=0x17 tuyen tinh — vaddr lay stride TU LENH (rs1[63:32]) ===\n");
 { bs.clear();
   unsigned long long r1 = 0x00001000ULL | (0x40ULL<<32);   // base=0x1000, stride-trong-lenh=0x40
   send(0x17, r1, rs2f(4,8,0x20)); idle();
   CHK("T1 so beat", (long)bs.size(), 4);
   CHK("T1 dest = 1 o moi beat", (long)(bs[0].dest&&bs[1].dest&&bs[2].dest&&bs[3].dest), 1);
   int ok=1; for(int i=0;i<4;i++) if(bs[i].va != (unsigned long long)(0x1000 + i*0x40)) ok=0;
   CHK("T1 vaddr = rs1[31:0] + row*rs1[63:32]  (KHONG dung thanh ghi stride=0x100)", ok, 1);
   CHK("T1 beat1 vaddr", (long)bs[1].va, 0x1040);
   int okl=1; for(int i=0;i<4;i++) if(bs[i].la != (unsigned)(0x20+i)) okl=0;
   CHK("T1 laddr van tang binh thuong nhu mvout thuong", okl, 1);
   drain(4); }

 printf("\n=== T2: funct=3 cung tham so — de doi chieu ===\n");
 { bs.clear();
   unsigned long long r1 = 0x00001000ULL | (0x40ULL<<32);
   send(3, r1, rs2f(4,8,0x20)); idle();
   CHK("T2 dest = 0", (long)bs[0].dest, 0);
   // CUNG r1 nhung nhanh nay doc rs1[39:0] -> base = 0x4000001000, KHONG phai 0x1000
   unsigned long long base40 = r1 & 0xFFFFFFFFFFULL;
   CHK("T2 base = rs1[39:0] (khac han rs1[31:0] cua nhanh spad)", (long)base40, 0x4000001000L);
   int ok=1; for(int i=0;i<4;i++) if(bs[i].va != base40 + (unsigned long long)i*0x100) ok=0;
   CHK("T2 vaddr = rs1[39:0] + row*stride  (dung thanh ghi stride=0x100)", ok, 1);
   CHK("T2 chenh lech base giua 2 nhanh = rs1[39:32] dich trai 32", (long)(base40-0x1000L), 0x4000000000L);
   drain(4); }

 printf("\n=== T3: funct=0x17 + POOLING — row_counter dong bang => vaddr KHONG DOI ===\n");
 { unsigned long long cfg = 2ULL|(1ULL<<4)|(2ULL<<6)|(4ULL<<24)|(2ULL<<32)|(2ULL<<40)|(4ULL<<48)|(4ULL<<56);
   send(0, cfg, 0xFFFFFFFF00000100ULL); idle();
   CHK("T3 pool_stride da bat", (long)R(pool_stride), 1);
   bs.clear();
   unsigned long long r1 = 0x00002000ULL | (0x40ULL<<32);
   send(0x17, r1, rs2f(1,8,0x50)); idle();
   CHK("T3 so beat = porows*pocols*size^2", (long)bs.size(), 16);
   int same=1; for(size_t i=0;i<bs.size();i++) if(bs[i].va != 0x2000ULL) same=0;
   CHK("T3 TAT CA 16 beat deu ghi vao CUNG MOT dia chi 0x2000", same, 1);
   CHK("T3 row_counter bi dong bang o 0", (long)R(row_counter), 0);
   int ladiff=0; for(size_t i=1;i<bs.size();i++) if(bs[i].la!=bs[0].la) ladiff=1;
   CHK("T3 laddr VAN quet dung theo pooling (nguon doc van dung)", ladiff, 1);
   drain(16); }

 printf("\n>>> TONG KET: %s (loi=%d)\n", fail?"CO LOI":"TAT CA PASS", fail);
 return fail!=0;}
