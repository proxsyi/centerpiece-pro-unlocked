// Sets default Cortex-M Thumb state for a raw zero-linked image before analysis.
import java.math.BigInteger;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.lang.Register;

public class SetThumbContext extends GhidraScript {
    @Override
    public void run() throws Exception {
        Register tmode = currentProgram.getRegister("TMode");
        if (tmode == null) {
            throw new IllegalStateException("TMode register missing for " + currentProgram.getLanguageID());
        }
        currentProgram.getProgramContext().setValue(
            tmode, currentProgram.getMinAddress(), currentProgram.getMaxAddress(), BigInteger.ONE);
        println("Set default TMode=1 across " + currentProgram.getMinAddress() + ".." + currentProgram.getMaxAddress());
    }
}
