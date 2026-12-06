// Restore the full analysis options before every REA/Ghidra workflow.
import ghidra.app.script.GhidraScript;
import java.util.Map;

//@category REA
public class SetAnalysisProfile extends GhidraScript {
    private static final String[] PROFILE_OPTIONS = {
        "Call Convention ID",
        "Decompiler Switch Analysis"
    };

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        Map<String, String> options = getCurrentAnalysisOptionsAndValues(currentProgram);
        for (String name : PROFILE_OPTIONS) {
            if (!options.containsKey(name)) {
                println("REA_PROFILE unavailable=" + name);
                continue;
            }
            setAnalysisOption(currentProgram, name, "true");
            println("REA_PROFILE full " + name + "=true");
        }
    }
}
