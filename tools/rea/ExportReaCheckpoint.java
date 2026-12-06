// Ghidra post-script: export strings, procedure inventory and resumable pseudocode.
// Static analysis only. Does not execute the target or access a console/network.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.decompiler.parallel.DecompileConfigurer;
import ghidra.app.decompiler.parallel.DecompilerCallback;
import ghidra.app.decompiler.parallel.ParallelDecompiler;
import generic.concurrent.GThreadPool;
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
import java.time.Instant;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicInteger;

//@category REA
public class ExportReaCheckpoint extends GhidraScript {
    private Path root;
    private String sha;
    private int total;
    private int decompileThreads;
    private String decompileStrategy = "auto";
    private long decompileElapsedMillis;
    private final long runStartedNanos = System.nanoTime();
    private final String runStartedAt = Instant.now().toString();
    private final AtomicInteger completed = new AtomicInteger();
    private final AtomicInteger failures = new AtomicInteger();
    private final Object failureLock = new Object();

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String mode;
        if (args.length == 0) {
            // Interactive entry point for Ghidra's Script Manager. This makes the
            // checkpoint exporter available as an opt-in action without changing
            // Ghidra's normal analyzer or import defaults.
            java.io.File input = askFile("Select the exact input binary for SHA-256", "Use File");
            java.io.File output = askDirectory("Checkpoint output directory", "Use Directory");
            boolean deep = askYesNo("Deep export", "Also export call edges and per-function pseudocode?\n\nThis runs after Ghidra analysis and does not accelerate initial import/auto-analysis.");
            int threads = askInt("Decompiler workers (1-64)", "Worker count");
            if (threads < 1 || threads > 64) throw new IllegalArgumentException("Worker count must be between 1 and 64");
            String strategy = askChoice("Decompiler strategy", "Choose strategy", List.of("auto", "parallel", "serial"), "auto");
            root = output.toPath().toAbsolutePath().normalize();
            sha = sha256(input.toPath());
            mode = deep ? "deep" : "inventory";
            decompileThreads = threads;
            decompileStrategy = parseStrategy(strategy);
        } else
        if (args.length >= 3 && args[0].equalsIgnoreCase("batch")) {
            Path manifest = Path.of(args[1]).toAbsolutePath().normalize();
            mode = args[2].toLowerCase();
            decompileThreads = args.length >= 4 ? parseThreadCount(args[3]) : Runtime.getRuntime().availableProcessors();
            if (args.length >= 5) decompileStrategy = parseStrategy(args[4]);
            Map<String, String[]> entries = new HashMap<>();
            for (String line : Files.readAllLines(manifest, StandardCharsets.UTF_8)) {
                if (line.isBlank() || line.startsWith("program\t")) continue;
                String[] fields = line.split("\t", 3);
                if (fields.length != 3) throw new IllegalArgumentException("invalid multi-import manifest row: " + line);
                entries.put(fields[0], fields);
            }
            String[] entry = entries.get(currentProgram.getName());
            if (entry == null) throw new IllegalArgumentException("no batch manifest entry for program " + currentProgram.getName());
            root = Path.of(entry[2]).toAbsolutePath().normalize();
            sha = entry[1].toLowerCase();
        } else {
            if (args.length < 2) throw new IllegalArgumentException("args: <output-dir> <input-sha256> [inventory|deep]");
            root = Path.of(args[0]).toAbsolutePath().normalize();
            sha = args[1].toLowerCase();
            mode = args.length >= 3 ? args[2].toLowerCase() : "inventory";
            decompileThreads = args.length >= 4 ? parseThreadCount(args[3]) : Runtime.getRuntime().availableProcessors();
            if (args.length >= 5) decompileStrategy = parseStrategy(args[4]);
        }
        if (!mode.equals("inventory") && !mode.equals("deep")) throw new IllegalArgumentException("mode must be inventory or deep");
        if (!sha.matches("[0-9a-f]{64}")) throw new IllegalArgumentException("invalid input SHA-256");
        Path marker = root.resolve("artifact.sha256");
        Files.createDirectories(root.resolve("functions"));
        if (Files.exists(marker) && !Files.readString(marker).trim().equals(sha)) {
            throw new IllegalStateException("output checkpoint belongs to a different input SHA-256");
        }
        atomicWrite(marker, sha + "\n");
        println("REA_CHECKPOINT START mode=" + mode + " program=" + currentProgram.getName() + " sha256=" + sha + " output=" + root);
        monitor.setMessage("Checkpoint exporter: writing inventory");
        monitor.setIndeterminate(true);
        updateProgress("inventory-exporting", "", "");
        exportInventory();
        if (mode.equals("deep")) {
            monitor.setMessage("Checkpoint exporter: exporting call references");
            updateProgress("call-edge-export", "", "");
            exportCalls(currentProgram.getListing());
            decompileFunctions();
        } else {
            updateProgress("inventory-complete", "", "");
            println("REA_CHECKPOINT inventory_complete functions=" + total);
        }
        String finalState = failures.get() == 0 ? "complete" : "complete-with-failures";
        updateProgress(finalState, "", "");
        monitor.setIndeterminate(false);
        monitor.setMessage("Checkpoint exporter: " + finalState);
        println("REA_CHECKPOINT " + finalState + " functions=" + completed.get() + "/" + total + " failed=" + failures.get() + " elapsed_ms=" + ((System.nanoTime() - runStartedNanos) / 1_000_000) + " output=" + root);
    }

    private static String sha256(Path path) throws Exception {
        java.security.MessageDigest digest = java.security.MessageDigest.getInstance("SHA-256");
        try (java.io.InputStream in = Files.newInputStream(path)) {
            byte[] buffer = new byte[1024 * 1024];
            int read;
            while ((read = in.read(buffer)) != -1) digest.update(buffer, 0, read);
        }
        StringBuilder result = new StringBuilder(64);
        for (byte b : digest.digest()) result.append(String.format("%02x", b & 0xff));
        return result.toString();
    }

    private void exportInventory() throws Exception {
        Path strings = root.resolve("strings.tsv");
        Path stringsTmp = strings.resolveSibling(strings.getFileName() + ".tmp");
        Path xrefs = root.resolve("string_xrefs.tsv");
        Path xrefsTmp = xrefs.resolveSibling(xrefs.getFileName() + ".tmp");
        Listing listing = currentProgram.getListing();
        try (BufferedWriter w = Files.newBufferedWriter(stringsTmp, StandardCharsets.UTF_8);
                BufferedWriter xrefWriter = Files.newBufferedWriter(xrefsTmp, StandardCharsets.UTF_8)) {
            w.write("address\tlength\ttype\tvalue\n");
            xrefWriter.write("string_address\tfrom_address\tfunction_entry\tfunction_name\treference_type\n");
            for (Data d : listing.getDefinedData(true)) {
                monitor.checkCancelled();
                Object value = d.getValue();
                String type = d.getDataType().getName();
                if (!(value instanceof String) && !type.toLowerCase().contains("string")) continue;
                w.write(d.getAddress() + "\t" + d.getLength() + "\t" + tsv(type) + "\t" + tsv(value == null ? "" : value.toString()) + "\n");
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(d.getAddress());
                while (refs.hasNext()) {
                    Reference ref = refs.next();
                    Function owner = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                    xrefWriter.write(d.getAddress() + "\t" + ref.getFromAddress() + "\t" + (owner == null ? "" : owner.getEntryPoint()) + "\t" + (owner == null ? "" : tsv(owner.getName())) + "\t" + ref.getReferenceType().getName() + "\n");
                }
            }
        }
        moveAtomic(stringsTmp, strings);
        moveAtomic(xrefsTmp, xrefs);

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
        long started = System.nanoTime();
        List<Function> pending = new ArrayList<>();
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        while (it.hasNext()) {
            monitor.checkCancelled();
            Function f = it.next();
            if (f.isExternal()) continue;
            Path out = functionPath(f);
            if (Files.isRegularFile(out) && Files.size(out) > 0) completed.incrementAndGet();
            else pending.add(f);
        }
        String strategy = decompileStrategy.equals("auto") ? (pending.size() < 32 ? "serial" : "parallel") : decompileStrategy;
        int workers = Math.max(1, Math.min(decompileThreads, pending.size()));
        monitor.setIndeterminate(false);
        monitor.initialize(total);
        monitor.setProgress(completed.get());
        monitor.setMessage("Checkpoint exporter: decompiling " + pending.size() + " remaining functions");
        updateProgress("decompiling", "", "");
        println("REA_DECOMPILE strategy=" + strategy + " workers=" + workers + " pending=" + pending.size());
        if (strategy.equals("serial")) decompileSerial(pending);
        else decompileParallel(pending, workers);
        decompileElapsedMillis = (System.nanoTime() - started) / 1_000_000;
        updateProgress(failures.get() == 0 ? "complete" : "complete-with-failures", "", "");
    }

    private DecompileConfigurer createConfigurer() {
        return decompiler -> {
            DecompileOptions options = new DecompileOptions();
            options.grabFromProgram(currentProgram);
            decompiler.setOptions(options);
            decompiler.toggleCCode(true);
            decompiler.toggleSyntaxTree(false);
        };
    }

    private void decompileParallel(List<Function> pending, int workers) throws Exception {
        DecompileConfigurer configurer = createConfigurer();
        DecompilerCallback<Void> callback = new DecompilerCallback<Void>(currentProgram, configurer) {
            @Override
            public Void process(DecompileResults result, ghidra.util.task.TaskMonitor taskMonitor) {
                Function f = result == null ? null : result.getFunction();
                String entry = f == null ? "unknown" : f.getEntryPoint().toString();
                String name = f == null ? "unknown" : f.getName();
                handleDecompileResult(result, f, entry, name);
                return null;
            }
        };
        try {
            GThreadPool.getSharedThreadPool("Parallel Decompiler").setMaxThreadCount(workers);
            ParallelDecompiler.decompileFunctions(callback, pending, monitor);
        } finally {
            callback.dispose();
        }
    }

    private void decompileSerial(List<Function> pending) throws Exception {
        DecompInterface decompiler = new DecompInterface();
        createConfigurer().configure(decompiler);
        if (!decompiler.openProgram(currentProgram)) throw new IllegalStateException("Decompiler could not open program");
        try {
            for (Function f : pending) {
                monitor.checkCancelled();
                handleDecompileResult(decompiler.decompileFunction(f, 120, monitor), f, f.getEntryPoint().toString(), f.getName());
            }
        } finally {
            decompiler.dispose();
        }
    }

    private void handleDecompileResult(DecompileResults result, Function f, String entry, String name) {
        try {
            if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null && f != null) {
                atomicWrite(functionPath(f), "// entry=" + entry + "\n// name=" + tsv(name) + "\n" + result.getDecompiledFunction().getC());
                int processed = completed.incrementAndGet() + failures.get();
                monitor.setProgress(processed);
                if (processed % 16 == 0 || processed == total) {
                    monitor.setMessage("Checkpoint exporter: decompiled " + processed + "/" + total + " functions");
                }
                if (processed % 16 == 0 || processed == total) updateProgress("decompiling", entry, name);
            } else {
                recordFailure(entry, name, result == null ? "no result" : result.getErrorMessage());
            }
        } catch (Exception e) {
            recordFailure(entry, name, e.toString());
        }
    }

    private static String parseStrategy(String value) {
        String strategy = value.toLowerCase();
        if (!strategy.equals("auto") && !strategy.equals("serial") && !strategy.equals("parallel")) {
            throw new IllegalArgumentException("decompile strategy must be auto, serial, or parallel");
        }
        return strategy;
    }

    private Path functionPath(Function f) {
        String entry = f.getEntryPoint().toString();
        String address = entry.replace(':', '_').replace(' ', '_');
        return root.resolve("functions").resolve(address + ".c");
    }

    private static int parseThreadCount(String value) {
        int count = Integer.parseInt(value);
        if (count < 1 || count > 64) throw new IllegalArgumentException("decompiler threads must be between 1 and 64");
        return count;
    }

    private void recordFailure(String entry, String name, String reason) {
        failures.incrementAndGet();
        synchronized (failureLock) {
            try {
                Files.writeString(root.resolve("failures.jsonl"), "{\"entry\":\"" + json(entry) + "\",\"name\":\"" + json(name) + "\",\"error\":\"" + json(reason) + "\"}\n", StandardCharsets.UTF_8, java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
                int processed = completed.get() + failures.get();
                monitor.setProgress(processed);
                if (processed % 16 == 0 || processed == total) updateProgress("decompiling", entry, name);
            } catch (Exception ignored) {
                // Preserve the decompiler failure count even if its diagnostic cannot be written.
            }
        }
    }

    private synchronized void updateProgress(String state, String entry, String name) throws Exception {
        String text = "{\n  \"state\": \"" + state + "\",\n  \"started_at\": \"" + runStartedAt + "\",\n  \"updated_at\": \"" + Instant.now().toString() + "\",\n  \"input_sha256\": \"" + sha + "\",\n  \"program\": \"" + json(currentProgram.getName()) + "\",\n  \"output_directory\": \"" + json(root.toString()) + "\",\n  \"completed_functions\": " + completed.get() + ",\n  \"total_functions\": " + total + ",\n  \"failed_functions\": " + failures.get() + ",\n  \"decompile_elapsed_ms\": " + decompileElapsedMillis + ",\n  \"run_elapsed_ms\": " + ((System.nanoTime() - runStartedNanos) / 1_000_000) + ",\n  \"current_entry\": \"" + json(entry) + "\",\n  \"current_name\": \"" + json(name) + "\"\n}\n";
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
