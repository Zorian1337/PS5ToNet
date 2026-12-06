// Ghidra post-script: export strings, procedure inventory and resumable pseudocode.
// Static analysis only. Does not execute the target or access a console/network.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;

import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;

import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

//@category REA
public class ExportReaCheckpoint extends GhidraScript {
    private Path root;
    private String sha;
    private int total;
    private final AtomicInteger completed = new AtomicInteger();
    private final AtomicInteger failures = new AtomicInteger();
    private final Object failureLock = new Object();

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) throw new IllegalArgumentException("args: <output-dir> <input-sha256> [inventory|deep]");
        root = Path.of(args[0]).toAbsolutePath().normalize();
        sha = args[1].toLowerCase();
        String mode = args.length >= 3 ? args[2].toLowerCase() : "inventory";
        if (!mode.equals("inventory") && !mode.equals("deep")) throw new IllegalArgumentException("mode must be inventory or deep");
        if (!sha.matches("[0-9a-f]{64}")) throw new IllegalArgumentException("invalid input SHA-256");
        Path marker = root.resolve("artifact.sha256");
        Files.createDirectories(root.resolve("functions"));
        if (Files.exists(marker) && !Files.readString(marker).trim().equals(sha)) {
            throw new IllegalStateException("output checkpoint belongs to a different input SHA-256");
        }
        atomicWrite(marker, sha + "\n");
        exportInventory();
        if (mode.equals("deep")) {
            exportCalls(currentProgram.getListing());
            decompileFunctions();
        } else {
            updateProgress("inventory-complete", "", "");
            println("REA_CHECKPOINT inventory_complete functions=" + total);
        }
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
        exportStringXrefs(listing);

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
        updateProgress("inventory-exporting", "", "");
    }

    private void exportStringXrefs(Listing listing) throws Exception {
        Path out = root.resolve("string_xrefs.tsv");
        Path tmp = out.resolveSibling(out.getFileName() + ".tmp");
        try (BufferedWriter w = Files.newBufferedWriter(tmp, StandardCharsets.UTF_8)) {
            w.write("string_address\tfrom_address\tfunction_entry\tfunction_name\treference_type\n");
            for (Data d : listing.getDefinedData(true)) {
                monitor.checkCancelled();
                Object value = d.getValue();
                if (!(value instanceof String) && !d.getDataType().getName().toLowerCase().contains("string")) continue;
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(d.getAddress());
                while (refs.hasNext()) {
                    Reference ref = refs.next();
                    Function owner = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                    w.write(d.getAddress() + "\t" + ref.getFromAddress() + "\t" + (owner == null ? "" : owner.getEntryPoint()) + "\t" + (owner == null ? "" : tsv(owner.getName())) + "\t" + ref.getReferenceType().getName() + "\n");
                }
            }
        }
        moveAtomic(tmp, out);
    }

    private void exportCalls(Listing listing) throws Exception {
        Path out = root.resolve("calls.tsv");
        Path tmp = out.resolveSibling(out.getFileName() + ".tmp");
        try (BufferedWriter w = Files.newBufferedWriter(tmp, StandardCharsets.UTF_8)) {
            w.write("caller_entry\tcaller_name\tfrom_address\ttarget_address\ttarget_entry\ttarget_name\treference_type\n");
            FunctionIterator functions = currentProgram.getFunctionManager().getFunctions(true);
            while (functions.hasNext()) {
                monitor.checkCancelled();
                Function caller = functions.next();
                if (caller.isExternal()) continue;
                InstructionIterator instructions = listing.getInstructions(caller.getBody(), true);
                while (instructions.hasNext()) {
                    monitor.checkCancelled();
                    Instruction ins = instructions.next();
                    Reference[] refs = currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress());
                    for (Reference ref : refs) {
                        if (!ref.getReferenceType().isCall()) continue;
                        Function target = currentProgram.getFunctionManager().getFunctionContaining(ref.getToAddress());
                        w.write(caller.getEntryPoint() + "\t" + tsv(caller.getName()) + "\t" + ref.getFromAddress() + "\t" + ref.getToAddress() + "\t" + (target == null ? "" : target.getEntryPoint()) + "\t" + (target == null ? "" : tsv(target.getName())) + "\t" + ref.getReferenceType().getName() + "\n");
                    }
                }
            }
        }
        moveAtomic(tmp, out);
    }

    private void decompileFunctions() throws Exception {
        DecompInterface decompiler = new DecompInterface();
        if (!decompiler.openProgram(currentProgram)) throw new IllegalStateException("Decompiler could not open program");
        try {
            FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
            while (it.hasNext()) {
                monitor.checkCancelled();
                Function f = it.next();
                if (f.isExternal()) continue;
                String entry = f.getEntryPoint().toString();
                String address = entry.replace(':', '_').replace(' ', '_');
                Path out = root.resolve("functions").resolve(address + ".c");
                if (Files.isRegularFile(out) && Files.size(out) > 0) { completed.incrementAndGet(); continue; }
                DecompileResults result = decompiler.decompileFunction(f, 120, monitor);
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    atomicWrite(out, "// entry=" + entry + "\n// name=" + tsv(f.getName()) + "\n" + result.getDecompiledFunction().getC());
                    completed.incrementAndGet();
                } else {
                    failures.incrementAndGet();
                    String reason = result == null ? "no result" : result.getErrorMessage();
                    Files.writeString(root.resolve("failures.jsonl"), "{\"entry\":\"" + json(entry) + "\",\"name\":\"" + json(f.getName()) + "\",\"error\":\"" + json(reason) + "\"}\n", StandardCharsets.UTF_8, java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
                }
                int processed = completed.get() + failures.get();
                if (processed % 16 == 0 || processed == total) updateProgress("decompiling", entry, f.getName());
            }
        } finally {
            decompiler.dispose();
        }
        updateProgress(failures.get() == 0 ? "complete" : "complete-with-failures", "", "");
    }

    private synchronized void updateProgress(String state, String entry, String name) throws Exception {
        String text = "{\n  \"state\": \"" + state + "\",\n  \"input_sha256\": \"" + sha + "\",\n  \"program\": \"" + json(currentProgram.getName()) + "\",\n  \"completed_functions\": " + completed.get() + ",\n  \"total_functions\": " + total + ",\n  \"failed_functions\": " + failures.get() + ",\n  \"current_entry\": \"" + json(entry) + "\",\n  \"current_name\": \"" + json(name) + "\"\n}\n";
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

