#include "VStoreController.h"
#include "VStoreController___024root.h"
#include "verilated.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static VStoreController* top;
static long cyc = 0;

#define R(x)  top->rootp->StoreController__DOT__##x
#define TR(x) top->rootp->StoreController__DOT__cmd_tracker__DOT__##x

struct Beat { int cycle, state; unsigned long long vaddr; unsigned laddr; int len, block, pool_en, store_en; };
static std::vector<Beat> beats;
static int trace_on = 0;

static void settle() { top->eval(); }

static void step(const char* tag = "") {
  settle();
  int fire = top->io_dma_req_valid && top->io_dma_req_ready;
  if (fire) beats.push_back({(int)cyc, (int)R(control_state), top->io_dma_req_bits_vaddr,
                             top->io_dma_req_bits_laddr_data, top->io_dma_req_bits_len,
                             top->io_dma_req_bits_block, top->io_dma_req_bits_pool_en,
                             top->io_dma_req_bits_store_en});
  if (trace_on)
    printf("  c%-4ld st=%d dv=%d dr=%d fire=%d | cmdrdy=%d deqv=%d | row=%d blk=%d | po=%d pc=%d wr=%d wc=%d | "
           "vaddr=%llx laddr=%d len=%d blk_o=%d pe=%d se=%d | busy=%d cmpv=%d cmpid=%d bleft=%d %s\n",
           cyc, (int)R(control_state), top->io_dma_req_valid, top->io_dma_req_ready, fire,
           top->io_cmd_ready, (int)R(_cmd_q_io_deq_valid),
           (int)R(row_counter), (int)R(block_counter), (int)R(porow_counter), (int)R(pocol_counter),
           (int)R(wrow_counter), (int)R(wcol_counter),
           (unsigned long long)top->io_dma_req_bits_vaddr, top->io_dma_req_bits_laddr_data,
           top->io_dma_req_bits_len, top->io_dma_req_bits_block,
           top->io_dma_req_bits_pool_en, top->io_dma_req_bits_store_en,
           top->io_busy, top->io_completed_valid, top->io_completed_bits,
           (int)TR(cmds_0_bytes_left), tag);
  top->clock = 1; top->eval();
  top->clock = 0; top->eval();
  cyc++;
}

static void reset() {
  top->reset = 1; top->clock = 0; top->io_cmd_valid = 0; top->io_dma_req_ready = 1;
  top->io_dma_resp_valid = 0; top->io_completed_ready = 1;
  for (int i = 0; i < 5; i++) step();
  top->reset = 0; step();
}

static void send(unsigned funct, unsigned long long rs1, unsigned long long rs2, unsigned rob = 0) {
  top->io_cmd_bits_cmd_inst_funct = funct;
  top->io_cmd_bits_cmd_rs1 = rs1;
  top->io_cmd_bits_cmd_rs2 = rs2;
  top->io_cmd_bits_rob_id_bits = rob;
  top->io_cmd_valid = 1;
  settle();
  while (!top->io_cmd_ready) step();      // cho toi khi hang doi nhan
  step("<-- ENQ");
  top->io_cmd_valid = 0;
}

static int idle_cycles(int maxc = 400) {  // chay toi khi ve IDLE va hang doi rong
  int n = 0;
  for (; n < maxc; n++) { settle(); if (R(control_state) == 0 && !(R(_cmd_q_io_deq_valid))) break; step(); }
  return n;
}

static unsigned long long mk_rs2(int rows, int cols, int laddr, int is_acc = 0) {
  unsigned long long v = (unsigned long long)laddr & 0x1FFF;
  v |= (unsigned long long)(cols & 0x7F) << 32;
  v |= (unsigned long long)(rows & 0x3F) << 48;
  v |= (unsigned long long)(is_acc & 1) << 31;
  return v;
}

int main(int argc, char** argv) {
  Verilated::commandArgs(argc, argv);
  top = new VStoreController;
  int fail = 0;
  auto CHECK = [&](const char* name, long got, long exp) {
    printf("  %-56s got=%-8ld exp=%-8ld %s\n", name, got, exp, got == exp ? "PASS" : "*** FAIL ***");
    if (got != exp) fail++;
  };

  reset();

  // ---------------- T1: lenh CONFIG ----------------
  printf("\n=== T1: CONFIG_STORE (funct=0, rs1[1:0]=2) ===\n");
  {
    unsigned long long rs1 = 0x0;
    rs1 |= 2;                       // rs1[1:0] = cmd_type = 2
    rs1 |= (unsigned long long)1 << 2;   // rs1[3:2] = activation = 1
    rs1 |= (unsigned long long)0xA << 20; // rs1[23:20] = acc_scale high
    unsigned long long rs2 = 0x00000080ULL;   // rs2[31:0] = stride = 0x80
    rs2 |= (unsigned long long)0x12345678ULL << 32; // acc_scale low
    long c0 = cyc; send(0, rs1, rs2);
    int n = 0; settle();
    while (R(_cmd_q_io_deq_valid)) { step("<-- CONFIG xu ly"); n++; }
    step();
    CHECK("T1 so chu ky tieu thu lenh CONFIG", n, 1);
    CHECK("T1 stride", (long)R(stride), 0x80);
    CHECK("T1 activation", (long)R(activation), 1);
    CHECK("T1 acc_scale", (long)R(acc_scale), 0xA12345678L);
    CHECK("T1 control_state van la IDLE", (long)R(control_state), 0);
    CHECK("T1 khong phat DMA nao", (long)beats.size(), 0);
    (void)c0;
  }

  // ---------------- T2: MVOUT 1 beat ----------------
  printf("\n=== T2: MVOUT rows=1 cols=8 (1 beat) ===\n");
  beats.clear();
  {
    send(3, 0x1000ULL, mk_rs2(1, 8, 0x40), 5);
    long start = cyc;
    int n = idle_cycles();
    CHECK("T2 so beat DMA", (long)beats.size(), 1);
    CHECK("T2 so chu ky FSM chiem giu", (long)n, 2);
    CHECK("T2 beat0 vaddr", (long)beats[0].vaddr, 0x1000);
    CHECK("T2 beat0 laddr", (long)beats[0].laddr, 0x40);
    CHECK("T2 beat0 len", (long)beats[0].len, 8);
    CHECK("T2 beat0 block", (long)beats[0].block, 0);
    CHECK("T2 beat0 store_en", (long)beats[0].store_en, 1);
    CHECK("T2 beat0 phat tai IDLE (state=0)", (long)beats[0].state, 0);
    CHECK("T2 tracker bytes_left = rows*blocks", (long)TR(cmds_0_bytes_left), 1);
    (void)start;
  }

  // ---------------- T3: MVOUT nhieu beat ----------------
  printf("\n=== T3: MVOUT rows=8 cols=40 (blocks=2 -> 16 beat) ===\n");
  beats.clear();
  {
    // giai phong tracker cua T2 truoc
    top->io_dma_resp_valid = 1; step(); top->io_dma_resp_valid = 0; step(); step();
    send(3, 0x2000ULL, mk_rs2(8, 40, 0x100), 7);
    int n = idle_cycles();
    CHECK("T3 so beat DMA", (long)beats.size(), 16);
    CHECK("T3 so chu ky FSM chiem giu", (long)n, 16);
    CHECK("T3 tracker bytes_left", (long)TR(cmds_0_bytes_left), 16);
    CHECK("T3 beat0 len (block 0)", (long)beats[0].len, 32);
    CHECK("T3 beat1 len (block cuoi)", (long)beats[1].len, 8);
    CHECK("T3 beat0 store_en", (long)beats[0].store_en, 0);
    CHECK("T3 beat1 store_en", (long)beats[1].store_en, 1);
    CHECK("T3 beat0 vaddr = base", (long)beats[0].vaddr, 0x2000);
    CHECK("T3 beat1 vaddr = base (cung hang)", (long)beats[1].vaddr, 0x2000);
    CHECK("T3 beat2 vaddr = base + stride", (long)beats[2].vaddr, 0x2000 + 0x80);
    CHECK("T3 beat0 laddr = base", (long)beats[0].laddr, 0x100);
    CHECK("T3 beat1 laddr = base + 32", (long)beats[1].laddr, 0x100 + 32);
    CHECK("T3 beat2 laddr = base + 1", (long)beats[2].laddr, 0x100 + 1);
    CHECK("T3 beat15 laddr = base + 32 + 7", (long)beats[15].laddr, 0x100 + 32 + 7);
  }

  // ---------------- T4: hoan thanh + bao ROB ----------------
  printf("\n=== T4: 16 phan hoi DMA -> io_completed ===\n");
  {
    int comp = -1;
    for (int i = 0; i < 16; i++) { top->io_dma_resp_valid = 1; step(); }
    top->io_dma_resp_valid = 0;
    for (int i = 0; i < 5 && comp < 0; i++) { settle(); if (top->io_completed_valid) comp = top->io_completed_bits; step(); }
    CHECK("T4 io_completed_bits = rob_id", (long)comp, 7);
    CHECK("T4 tracker giai phong (io_busy)", (long)top->io_busy, 0);
  }

  printf("\n>>> TONG KET: %s (so loi = %d)\n", fail ? "CO LOI" : "TAT CA PASS", fail);
  delete top;
  return fail != 0;
}
