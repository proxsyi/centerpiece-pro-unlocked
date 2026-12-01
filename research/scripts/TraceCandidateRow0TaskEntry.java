import ghidra.app.script.GhidraScript;
import ghidra.framework.model.ProjectLocator;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import java.io.BufferedWriter;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardOpenOption;
import java.security.MessageDigest;
import java.util.Locale;

/**
 * Candidate-only trace. This script mutates the open Ghidra Program by setting
 * Thumb context and creating disassembly/function data. It therefore requires
 * an explicitly named disposable project nested under a caller-supplied scratch
 * root, plus an explicit confirmation argument. Never run it on a reference or
 * original project.
 *
 * Args: <scratch-root> <new-output-path> --confirm-disposable-copy-mutation
 */
public class TraceCandidateRow0TaskEntry extends GhidraScript {
    private static final String CONFIRM = "--confirm-disposable-copy-mutation";
    private static final String EXPECTED_PROGRAM = "cp-pro-mcu-0.6.2-362dfdd";
    private static final String EXPECTED_IMAGE_HASH =
        "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43";
    private static final long EXPECTED_TARGET = 0x20005208L;
    private BufferedWriter out;

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 3 || !CONFIRM.equals(args[2])) {
            throw new Exception("Expected <scratch-root> <new-output-path> " + CONFIRM);
        }

        if (currentProgram == null || currentProgram.getDomainFile() == null) {
            throw new Exception("No saved Ghidra program is open");
        }
        ProjectLocator locator = currentProgram.getDomainFile().getProjectLocator();
        if (locator == null) throw new Exception("Program has no project locator");
        Path scratchRoot = Paths.get(args[0]).toRealPath();
        Path projectDir = locator.getProjectDir().toPath().toRealPath();
        String projectName = locator.getName().toLowerCase(Locale.ROOT);
        if (!projectDir.startsWith(scratchRoot) || projectDir.equals(scratchRoot) ||
            !projectName.contains("disposable")) {
            throw new Exception("Refusing to mutate a project not explicitly named as a disposable copy " +
                "inside the supplied scratch root");
        }

        Path output = resolveNewOutput(scratchRoot, args[1]);
        if (!currentProgram.getName().contains(EXPECTED_PROGRAM))
            throw new Exception("Unexpected program: " + currentProgram.getName());
        if (!currentProgram.getImageBase().getOffsetAsBigInteger().equals(BigInteger.ZERO))
            throw new Exception("Unexpected image base: " + currentProgram.getImageBase());

        byte[] image = new byte[153296];
        currentProgram.getMemory().getBytes(toAddr(0), image);
        String imageHash = hex(MessageDigest.getInstance("SHA-256").digest(image));
        if (!imageHash.equals(EXPECTED_IMAGE_HASH))
            throw new Exception("Candidate image hash mismatch");
        long target = Integer.toUnsignedLong(currentProgram.getMemory().getInt(toAddr(0x141f0)));
        if (target != EXPECTED_TARGET)
            throw new Exception(String.format("Unexpected target literal at 0x141f0: 0x%08x", target));

        Path tempOutput = Files.createTempFile(output.getParent(), ".row0-task-entry-", ".tmp");
        boolean moved = false;
        try {
            try (BufferedWriter writer = Files.newBufferedWriter(tempOutput, StandardCharsets.UTF_8,
                    StandardOpenOption.WRITE, StandardOpenOption.TRUNCATE_EXISTING)) {
                out = writer;
                emit("PROGRAM=" + currentProgram.getName() + " LANGUAGE=" + currentProgram.getLanguageID() +
                    " IMAGE_BASE=" + currentProgram.getImageBase());
                emit("PROJECT_NAME=" + locator.getName() + " PROJECT_WITHIN_SCRATCH_ROOT=true");
                emit("IMAGE_BYTES=" + image.length + " SHA256=" + imageHash);
                emit(String.format("LITERAL_0x141f0=0x%08x", target));
                Register tmode = currentProgram.getProgramContext().getRegister("TMode");
                emit("TMODE_REGISTER=" + (tmode == null ? "missing" : tmode.getName()));
                Address entry = toAddr(0xe2a0);
                if (tmode != null)
                    currentProgram.getProgramContext().setValue(tmode, entry, entry, BigInteger.ONE);
                boolean decoded = disassemble(entry);
                emit("DISASSEMBLE_ENTRY_0xe2a0=" + decoded);
                Function function = getFunctionAt(entry);
                if (function == null) function = createFunction(entry, "candidate_row0_task_entry_e2a0");
                if (function == null) throw new Exception("Could not create a function at 0xe2a0");
                emit("FUNCTION=" + function.getName() + " ENTRY=" + function.getEntryPoint() +
                    " BODY_BYTES=" + function.getBody().getNumAddresses());
                for (AddressRange range : function.getBody().getAddressRanges())
                    emit("BODY_RANGE=" + range.getMinAddress() + ".." + range.getMaxAddress());
                int instructionCount = 0;
                int direct141e8 = 0;
                int direct13dc4 = 0;
                int direct1d8ac = 0;
                InstructionIterator iterator = currentProgram.getListing().getInstructions(function.getBody(), true);
                while (iterator.hasNext()) {
                    Instruction instruction = iterator.next();
                    instructionCount++;
                    if (!instruction.getFlowType().isCall()) continue;
                    Address[] flows = instruction.getFlows();
                    if (flows.length == 0) {
                        emit("CALL_SITE=" + instruction.getAddress() + " FLOW=" + instruction.getFlowType() +
                            " INSTRUCTION=" + instruction + " TARGET=indirect-or-unknown");
                        continue;
                    }
                    for (Address flow : flows) {
                        emit("CALL_SITE=" + instruction.getAddress() + " TARGET=" + flow + " INSTRUCTION=" + instruction);
                        if (flow.equals(toAddr(0x141e8))) direct141e8++;
                        if (flow.equals(toAddr(0x13dc4))) direct13dc4++;
                        if (flow.equals(toAddr(0x1d8ac))) direct1d8ac++;
                    }
                }
                emit("BODY_INSTRUCTIONS=" + instructionCount + " CALLS_141e8=" + direct141e8 +
                    " CALLS_13dc4=" + direct13dc4 + " CALLS_1d8ac=" + direct1d8ac);
                emit("REFERENCES_TO_0x200048c0:");
                Reference[] refs = getReferencesTo(toAddr(0x200048c0));
                if (refs.length == 0) emit("NONE");
                for (Reference ref : refs)
                    emit("REF=" + ref.getFromAddress() + " TYPE=" + ref.getReferenceType());
                emit("REFERENCES_TO_0x141e8:");
                refs = getReferencesTo(toAddr(0x141e8));
                if (refs.length == 0) emit("NONE");
                for (Reference ref : refs)
                    emit("REF=" + ref.getFromAddress() + " TYPE=" + ref.getReferenceType());
            }
            Files.move(tempOutput, output);
            moved = true;
        } finally {
            out = null;
            if (!moved) Files.deleteIfExists(tempOutput);
        }
    }

    private static Path resolveNewOutput(Path scratchRoot, String rawPath) throws Exception {
        Path requested = Paths.get(rawPath).toAbsolutePath().normalize();
        Path requestedParent = requested.getParent();
        if (requestedParent == null || requested.getFileName() == null)
            throw new Exception("Output path must name a file inside the scratch root");
        Path realParent = requestedParent.toRealPath();
        Path output = realParent.resolve(requested.getFileName());
        if (!output.startsWith(scratchRoot))
            throw new Exception("Output path must remain inside the supplied scratch root");
        if (Files.exists(output, LinkOption.NOFOLLOW_LINKS))
            throw new Exception("Refusing to overwrite existing output: " + output.getFileName());
        return output;
    }

    private void emit(String text) throws Exception {
        out.write(text);
        out.newLine();
    }

    private static String hex(byte[] bytes) {
        StringBuilder result = new StringBuilder(bytes.length * 2);
        for (byte value : bytes) result.append(String.format("%02x", value & 0xff));
        return result.toString();
    }
}
