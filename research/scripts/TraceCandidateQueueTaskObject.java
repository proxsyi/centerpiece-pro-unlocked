import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import java.io.BufferedWriter;
import java.io.FileWriter;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class TraceCandidateQueueTaskObject extends GhidraScript {
    private BufferedWriter out;

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new Exception("Expected output path");
        try (BufferedWriter writer = new BufferedWriter(new FileWriter(args[0]))) {
            out = writer;
            emit("PROGRAM=" + currentProgram.getName() +
                " FUNCTION_COUNT=" + currentProgram.getFunctionManager().getFunctionCount());
            emit("LANGUAGE=" + currentProgram.getLanguageID() + " IMAGE_BASE=" +
                currentProgram.getImageBase());

            long[] values = {0x200048c0L, 0x20005208L, 0x2000755cL, 0x20000c30L};
            scanInitializedMemory(values);
            for (long value : values) {
                printReferences("RAM_VALUE", value);
            }

            long[] targets = {0x14134L, 0x141e8L, 0x141f4L, 0x14264L, 0x13cccL,
                0x1d51aL, 0x1d542L, 0x1d422L, 0x1d456L, 0x18f8L,
                0x0b0ccL, 0x0b104L, 0x0b168L, 0x0b2acL, 0x0b2f4L,
                0x200048c0L, 0x20005208L};
            for (long target : targets) printReferences("TARGET", target);

            long[][] dataWords = {{0xb35cL, 0xb364L}, {0x141e4L, 0x141f4L},
                {0x1a30L, 0x1a38L}, {0xb3e4L, 0xb3ecL}, {0xae74L, 0xae7cL},
                {0xafb0L, 0xafb8L}};
            for (long[] range : dataWords) printDataWords(range[0], range[1]);

            long[][] ranges = {{0x0b0ccL, 0x0b104L}, {0x0b104L, 0x0b14aL},
                {0x0b168L, 0x0b1c8L}, {0x0b2acL, 0x0b2f4L}, {0x0b2f4L, 0x0b364L},
                {0x14134L, 0x141e2L}, {0x141e8L, 0x141f4L},
                {0x141f4L, 0x14264L}, {0x14264L, 0x142b8L}, {0x13cccL, 0x13d40L},
                {0x1d422L, 0x1d456L}, {0x1d456L, 0x1d480L},
                {0x1d51aL, 0x1d564L}, {0x1d542L, 0x1d564L},
                {0x18f8L, 0x1990L}};
            for (long[] range : ranges) printInstructions(range[0], range[1]);
        }
    }

    private void emit(String s) throws Exception { out.write(s); out.newLine(); }

    private void scanInitializedMemory(long[] values) throws Exception {
        emit("\n=== ALIGNED LITTLE-ENDIAN IMAGE-WORD SCAN ===");
        for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
            if (!block.isInitialized() || block.getSize() > Integer.MAX_VALUE) continue;
            int n = (int) block.getSize();
            byte[] bytes = new byte[n];
            currentProgram.getMemory().getBytes(block.getStart(), bytes);
            for (int i = 0; i + 4 <= n; i += 4) {
                long word = ((long)bytes[i] & 0xff) | (((long)bytes[i + 1] & 0xff) << 8) |
                    (((long)bytes[i + 2] & 0xff) << 16) | (((long)bytes[i + 3] & 0xff) << 24);
                for (long value : values) {
                    if (word == value) {
                        Address slot = block.getStart().add(i);
                        emit(String.format("WORD slot=%s value=0x%08x block=%s", slot, word, block.getName()));
                        printReferences("LITERAL_XREF", slot.getOffset());
                    }
                }
            }
        }
    }

    private void printDataWords(long start, long end) throws Exception {
        emit(String.format("\n=== DATA WORDS [0x%08x,0x%08x) ===", start, end));
        for (long p = start; p + 4 <= end; p += 4) {
            Address a = toAddr(p);
            byte[] b = new byte[4];
            currentProgram.getMemory().getBytes(a, b);
            long w = ((long)b[0] & 0xff) | (((long)b[1] & 0xff) << 8) |
                (((long)b[2] & 0xff) << 16) | (((long)b[3] & 0xff) << 24);
            emit(String.format("%s raw=%02x%02x%02x%02x word=0x%08x", a,
                b[0] & 0xff, b[1] & 0xff, b[2] & 0xff, b[3] & 0xff, w));
        }
    }

    private void printReferences(String label, long target) throws Exception {
        Address a = toAddr(target);
        Function f = getFunctionContaining(a);
        emit(String.format("\n=== %s 0x%08x function=%s ===", label, target,
            f == null ? "UNRESOLVED" : f.getName() + "@" + f.getEntryPoint()));
        Reference[] refs = getReferencesTo(a);
        if (refs.length == 0) emit("NONE");
        for (Reference ref : refs) {
            Address from = ref.getFromAddress();
            Instruction ins = currentProgram.getListing().getInstructionAt(from);
            emit(String.format("REF from=%s type=%s instruction=%s function=%s", from,
                ref.getReferenceType(), ins == null ? "DATA_OR_UNDECODED" : ins,
                getFunctionContaining(from) == null ? "UNRESOLVED" :
                    getFunctionContaining(from).getName() + "@" + getFunctionContaining(from).getEntryPoint()));
            printNearby(from);
        }
    }

    private void printNearby(Address center) throws Exception {
        Instruction at = currentProgram.getListing().getInstructionAt(center);
        if (at == null) return;
        List<Instruction> before = new ArrayList<>();
        Instruction cur = at;
        for (int i = 0; i < 8; i++) {
            cur = currentProgram.getListing().getInstructionBefore(cur.getAddress());
            if (cur == null) break;
            before.add(cur);
        }
        Collections.reverse(before);
        for (Instruction ins : before) emit("  " + ins.getAddress() + " " + ins);
        cur = at;
        for (int i = 0; i < 8 && cur != null; i++) {
            emit("  " + cur.getAddress() + " " + cur);
            cur = currentProgram.getListing().getInstructionAfter(cur.getAddress());
        }
    }

    private void printInstructions(long start, long end) throws Exception {
        emit(String.format("\n=== INSTRUCTIONS [0x%08x,0x%08x) ===", start, end));
        InstructionIterator it = currentProgram.getListing().getInstructions(toAddr(start), true);
        while (it.hasNext()) {
            Instruction ins = it.next();
            if (ins.getAddress().getOffset() >= end) break;
            Function f = getFunctionContaining(ins.getAddress());
            emit(String.format("%s %s function=%s", ins.getAddress(), ins,
                f == null ? "UNRESOLVED" : f.getName() + "@" + f.getEntryPoint()));
        }
    }
}
