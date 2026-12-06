// Ghidra post-script: export strings, procedure inventory and resumable pseudocode.
// Static analysis only. Does not execute the target or access a console/network.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.data.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Listing;

import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;

public class ExportReaCheckpoint extends GhidraScript {
    private Path root;
    private String sha;
    private int total;
    private int completed;
    private int failures;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) throw new IllegalArgumentException("args: <output-dir> <input-sha256>");
        root = Path.of(args[0]).toAbsolutePath().normalize();
        sha = args[1].toLowerCase();
        if (!sha.matches("[0-9a-f]{64}")) throw new IllegalArgumentException("invalid input SHA-256");
        Path marker = root.resolve("artifact.sha256");
        Files.createDirectories(root.resolve("functions"));
        if (Files.exists(marker) && !Files.readString(marker).trim().equals(sha)) {
            throw new IllegalStateException("output checkpoint belongs to a different input SHA-256");
        }
        atomicWrite(marker, sha + "\n");
        exportInventory();
        decompileFunctions();
    }

    private void exportInventory() throws Exception {
        Path strings = root.resolve("strings.tsv");
        Path stringsTmp = strings.resolveSibling(strings.getFileName() + ".tmp");
        Listing listing = currentProgram.getListing();
        try (BufferedWriter w = Files.newBufferedWriter(stringsTmp, StandardCharsets.UTF_8)) {
            w.write("address\tlength\ttype\tvalue\n");
            for (Data d : listing.getDefinedData(true)) {
                monitor.checkCancelled();
                Object value = d.getValue();
                String type = d.getDataType().getName();
                if (!(value instanceof String) && !type.toLowerCase().contains("string")) continue;
                w.write(d.getAddress() + "\t" + d.getLength() + "\t" + tsv(type) + "\t" + tsv(value == null ? "" : value.toString()) + "\n");
            }
        }
        moveAtomic(stringsTmp, strings);

        Path inventory = root.resolve("procedures.tsv");
        Path inventoryTmp = inventory.resolveSibling(inventory.getFileName() + ".tmp");
        total = 0;
        try (BufferedWriter w = Files.newBufferedWriter(inventoryTmp, StandardCharsets.UTF_8)) {
            w.write("entry\tname\texternal\tthunk\tbody_bytes\n");
            FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
            while (it.hasNext()) {
                monitor.checkCancelled();
                Function f = it.next();
                if (!f.isExternal()) total++;
                w.write(f.getEntryPoint() + "\t" + tsv(f.getName()) + "\t" + f.isExternal() + "\t" + f.isThunk() + "\t" + f.getBody().getNumAddresses() + "\n");
            }
        }
        moveAtomic(inventoryTmp, inventory);
        updateProgress("inventory-complete", "", "");
    }

    private void decompileFunctions() throws Exception {
        DecompInterface decomp = new DecompInterface();
        if (!decomp.openProgram(currentProgram)) throw new IllegalStateException("Ghidra decompiler could not open program");
        try {
            FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
            while (it.hasNext()) {
                monitor.checkCancelled();
                Function f = it.next();
                if (f.isExternal()) continue;
                String address = f.getEntryPoint().toString().replace(':', '_').replace(' ', '_');
                Path out = root.resolve("functions").resolve(address + ".c");
                if (Files.isRegularFile(out) && Files.size(out) > 0) { completed++; continue; }

                DecompileResults result = decomp.decompileFunction(f, 120, monitor);
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    atomicWrite(out, "// entry=" + f.getEntryPoint() + "\n// name=" + tsv(f.getName()) + "\n" + result.getDecompiledFunction().getC());
                    completed++;
                } else {
                    failures++;
                    Path err = root.resolve("failures.jsonl");
                    Files.writeString(err, "{\"entry\":\"" + f.getEntryPoint() + "\",\"name\":\"" + json(f.getName()) + "\",\"error\":\"" + json(result == null ? "no result" : result.getErrorMessage()) + "\"}\n", StandardCharsets.UTF_8, java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
                }
                updateProgress("decompiling", f.getEntryPoint().toString(), f.getName());
                println("REA_CHECKPOINT completed=" + completed + " total=" + total + " failed=" + failures + " current=" + f.getEntryPoint());
            }
        } finally {
            decomp.dispose();
        }
        updateProgress(failures == 0 ? "complete" : "complete-with-failures", "", "");
    }

    private void updateProgress(String state, String entry, String name) throws Exception {
        String text = "{\n  \"state\": \"" + state + "\",\n  \"input_sha256\": \"" + sha + "\",\n  \"program\": \"" + json(currentProgram.getName()) + "\",\n  \"completed_functions\": " + completed + ",\n  \"total_functions\": " + total + ",\n  \"failed_functions\": " + failures + ",\n  \"current_entry\": \"" + json(entry) + "\",\n  \"current_name\": \"" + json(name) + "\"\n}\n";
        atomicWrite(root.resolve("progress.json"), text);
    }

    private static String tsv(String s) { return s.replace("\\", "\\\\").replace("\t", "\\t").replace("\r", "\\r").replace("\n", "\\n"); }
    private static String json(String s) { return s.replace("\\", "\\\\").replace("\"", "\\\"").replace("\r", "\\r").replace("\n", "\\n"); }

    private static void atomicWrite(Path path, String value) throws Exception {
        Files.createDirectories(path.getParent());
        Path tmp = path.resolveSibling(path.getFileName() + ".tmp");
        Files.writeString(tmp, value, StandardCharsets.UTF_8);
        moveAtomic(tmp, path);
    }

    private static void moveAtomic(Path tmp, Path path) throws Exception {
        try { Files.move(tmp, path, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING); }
        catch (AtomicMoveNotSupportedException e) { Files.move(tmp, path, StandardCopyOption.REPLACE_EXISTING); }
    }
}
