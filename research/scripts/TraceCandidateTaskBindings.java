import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class TraceCandidateTaskBindings extends GhidraScript {
    private BufferedWriter out;

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new Exception("Expected output path");
        try (BufferedWriter writer = new BufferedWriter(new FileWriter(args[0]))) {
            out = writer;
            emit("PROGRAM=" + currentProgram.getName() + " FUNCTIONS=" +
                currentProgram.getFunctionManager().getFunctionCount());
            emit("LANGUAGE=" + currentProgram.getLanguageID() + " IMAGE_BASE=" +
                currentProgram.getImageBase());
            long[] targets = {
                0x18f8L, 0x18f9L, 0x98dcL, 0x98ddL, 0xe2a0L, 0xe2a1L,
                0x42b0L, 0x42b1L, 0x13c48L, 0x13c49L, 0x13cccL, 0x13ccdL,
                0x13d24L, 0x13d25L, 0x141f4L, 0x141f5L,
                0x200047e8L, 0x200048c0L, 0x20004f50L, 0x20005208L
            };
            scanInitializedWords(targets);
            for (long target : targets) printReferences(target);
            long[][] ranges = {
                {0x4268L, 0x42b0L}, {0x42b0L, 0x42b0L + 0x6aL},
                {0x13c48L, 0x13d24L}, {0x13d24L, 0x13dbcL},
                {0xd200L, 0xd298L}, {0x14ef0L, 0x14f14L},
                {0x141e8L, 0x14264L}, {0x98dcL, 0x9978L}
            };
            for (long[] range : ranges) printInstructions(range[0], range[1]);
            printWords(0x1e620L, 0x1e680L);
            printWords(0x13db0L, 0x13dbcL);
            printWords(0x42a0L, 0x42b0L);
            printWords(0xd260L, 0xd298L);
        }
    }

    private void emit(String s) throws Exception { out.write(s); out.newLine(); }

    private void scanInitializedWords(long[] targets) throws Exception {
        emit("\n=== ALIGNED LITTLE-ENDIAN WORD SCAN OF INITIALIZED BLOCKS ===");
        for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
            if (!block.isInitialized() || block.getSize() > Integer.MAX_VALUE) continue;
            int n = (int)block.getSize();
            byte[] bytes = new byte[n];
            currentProgram.getMemory().getBytes(block.getStart(), bytes);
            for (int i = 0; i + 4 <= n; i += 4) {
                long word = ((long)bytes[i] & 0xff) | (((long)bytes[i + 1] & 0xff) << 8) |
                    (((long)bytes[i + 2] & 0xff) << 16) | (((long)bytes[i + 3] & 0xff) << 24);
                for (long target : targets) {
                    if (word == target) {
                        Address slot = block.getStart().add(i);
                        emit(String.format("WORD slot=%s value=0x%08x block=%s", slot, word, block.getName()));
                        printReferences(slot.getOffset());
                    }
                }
            }
        }
    }

    private void printReferences(long target) throws Exception {
        Address address = toAddr(target);
        Reference[] refs = getReferencesTo(address);
        Function function = getFunctionContaining(address);
        emit(String.format("\n=== REFERENCES_TO 0x%08x function=%s count=%d ===", target,
            function == null ? "UNRESOLVED" : function.getName() + "@" + function.getEntryPoint(), refs.length));
        if (refs.length == 0) emit("NONE");
        for (Reference ref : refs) {
            Address from = ref.getFromAddress();
            Instruction ins = currentProgram.getListing().getInstructionAt(from);
            Function caller = getFunctionContaining(from);
            emit(String.format("REF from=%s type=%s instruction=%s function=%s", from,
                ref.getReferenceType(), ins == null ? "DATA_OR_UNDECODED" : ins,
                caller == null ? "UNRESOLVED" : caller.getName() + "@" + caller.getEntryPoint()));
        }
    }

    private void printInstructions(long start, long end) throws Exception {
        emit(String.format("\n=== LISTING [0x%08x,0x%08x) ===", start, end));
        InstructionIterator it = currentProgram.getListing().getInstructions(toAddr(start), true);
        while (it.hasNext()) {
            Instruction ins = it.next();
            if (ins.getAddress().getOffset() >= end) break;
            Function function = getFunctionContaining(ins.getAddress());
            emit(String.format("%s %s function=%s", ins.getAddress(), ins,
                function == null ? "UNRESOLVED" : function.getName() + "@" + function.getEntryPoint()));
        }
    }

    private void printWords(long start, long end) throws Exception {
        emit(String.format("\n=== RAW WORDS [0x%08x,0x%08x) ===", start, end));
        for (long p = start; p + 4 <= end; p += 4) {
            Address address = toAddr(p);
            byte[] bytes = new byte[4];
            currentProgram.getMemory().getBytes(address, bytes);
            long word = ((long)bytes[0] & 0xff) | (((long)bytes[1] & 0xff) << 8) |
                (((long)bytes[2] & 0xff) << 16) | (((long)bytes[3] & 0xff) << 24);
            emit(String.format("%s bytes=%02x%02x%02x%02x word=0x%08x", address,
                bytes[0] & 0xff, bytes[1] & 0xff, bytes[2] & 0xff, bytes[3] & 0xff, word));
        }
    }
}
