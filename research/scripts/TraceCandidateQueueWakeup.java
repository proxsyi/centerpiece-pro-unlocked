import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class TraceCandidateQueueWakeup extends GhidraScript {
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
            long[] targets = {0x14134L, 0x1d456L, 0x1d7eaL, 0x1d878L,
                0x1d5d4L, 0x14488L, 0x14a60L, 0x18f8L, 0x141f4L};
            for (long target : targets) printReferences(target);
            long[][] ranges = {
                {0x14134L, 0x141e2L}, {0x1d456L, 0x1d464L},
                {0x1d7eaL, 0x1d878L}, {0x1d878L, 0x1d8a6L},
                {0x1d5c4L, 0x1d5e8L}, {0x14488L, 0x144ecL},
                {0x14a60L, 0x14ab0L}, {0x18f8L, 0x1990L},
                {0x141f4L, 0x14264L}};
            for (long[] range : ranges) printInstructions(range[0], range[1]);
        }
    }

    private void emit(String s) throws Exception { out.write(s); out.newLine(); }

    private void printReferences(long target) throws Exception {
        Address a = toAddr(target);
        Function f = getFunctionContaining(a);
        emit(String.format("\n=== REFERENCES_TO 0x%08x function=%s ===", target,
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