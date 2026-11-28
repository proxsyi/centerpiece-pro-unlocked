// Enumerate static references into the candidate task-setup pointer data.
// Run against the hash-pinned raw candidate as ARM:LE:32:v8T at base 0.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.util.TreeSet;

public class TraceCandidateDataXrefs extends GhidraScript {
    @Override
    protected void run() throws Exception {
        var rm = currentProgram.getReferenceManager();
        var unique = new TreeSet<String>();
        println("IMAGE=" + currentProgram.getExecutablePath());
        println("FUNCTION_COUNT=" + currentProgram.getFunctionManager().getFunctionCount());
        for (long target = 0x1e100; target < 0x1e180; target++) {
            Address a = toAddr(target);
            ReferenceIterator iter = rm.getReferencesTo(a);
            while (iter.hasNext()) {
                Reference r = iter.next();
                unique.add(String.format(
                    "DATA_XREF target=%s from=%s type=%s operand=%d source=%s",
                    a, r.getFromAddress(), r.getReferenceType(),
                    r.getOperandIndex(), r.getSource()));
            }
        }
        for (String row : unique) {
            println(row);
        }
        println("DATA_XREF_COUNT=" + unique.size());
        for (long target : new long[] {0x14ef0, 0x14ef1, 0x1e150}) {
            Address a = toAddr(target);
            ReferenceIterator iter = rm.getReferencesTo(a);
            int count = 0;
            while (iter.hasNext()) {
                Reference r = iter.next();
                count++;
                println(String.format(
                    "TARGET_XREF target=%s from=%s type=%s operand=%d source=%s",
                    a, r.getFromAddress(), r.getReferenceType(),
                    r.getOperandIndex(), r.getSource()));
            }
            println(String.format("TARGET %s XREF_COUNT=%d", a, count));
        }
    }
}
