package org.mpii.jami;

import org.apache.logging.log4j.LogManager;
import org.apache.logging.log4j.Logger;
import org.mpii.jami.cmi.Cube;
import org.mpii.jami.cmi.IterativePartitioning;
import org.mpii.jami.helpers.*;
import org.mpii.jami.input.ExpressionData;
import org.mpii.jami.input.InteractionData;
import org.mpii.jami.model.Triplet;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.stream.Collectors;
import java.util.stream.IntStream;

/**
 * Created by fuksova on 3/14/17. modified by mlist
 */
public class CompleteRun{
    private static final Logger logger = LogManager.getLogger("JAMI");
    private String separator = "\t";
    public boolean completed;
    public int tripletsWrittenToDisk;
    private File outputFile;
    private File fileGenesMiRNA;
    private File fileGeneExpr;
    private File filemiRExpr;
    private int numberOfPermutations;
    private ExpressionData geneExpr;
    private ExpressionData miRExpr;
    private BufferedWriter bw;
    private boolean tripleFormat;
    private String method;
    private int numberOfBins = 0;
    private int numberOfThreads;
    private boolean header;
    private boolean considerZeros;
    private double pValueCutoff;
    private HashSet<String> selectedGenes;
    private List<Triplet> triplets;
    private List<Triplet> omittedTriplets;
    private Cube initialCube;
    private int batchSize;
    final double progressMinDiff = 0.01;
    private boolean restricted = false;
    private double pChiSquare;
    private NonRepetitiveLogger nonRepetitiveLogger = new NonRepetitiveLogger();
    long seed;

    public CompleteRun(File fileGenesMiRNA, File fileGeneExpr, File filemiRExpr, File outputFile,
                       SettingsManager settingsManager){
        this.tripletsWrittenToDisk = 0;
        this.completed = false;
        this.header = (boolean) settingsManager.get("header");
        this.method = (String) settingsManager.get("method");
        this.numberOfBins = (int) settingsManager.get("numberOfBins");
        this.outputFile = outputFile;
        this.fileGenesMiRNA = fileGenesMiRNA;
        this.fileGeneExpr = fileGeneExpr;
        this.filemiRExpr = filemiRExpr;
        this.tripleFormat = (boolean) settingsManager.get("tripleFormat");
        this.numberOfThreads = (int) settingsManager.get("numberOfThreads");
        this.numberOfPermutations = (int) settingsManager.get("numberOfPermutations");
        this.pValueCutoff = (double) settingsManager.get("pValueCutoff");
        this.selectedGenes = (HashSet<String>) settingsManager.get("selectedGenes");
        this.restricted = (boolean) settingsManager.get("restricted");
        this.batchSize = (int) settingsManager.get("batchSize");
        this.considerZeros = (boolean) settingsManager.get("considerZeros");
        this.pChiSquare = (double) settingsManager.get("pChiSquare");
        this.seed = (long) settingsManager.get("seed");
    }

    public String getSeparator() {
        return separator;
    }

    public void setSeparator(String separator) {
        this.separator = separator;
    }

    public int getNumberOfPermutations() {
        return numberOfPermutations;
    }

    public void setNumberOfPermutations(int numberOfPermutations) {
        this.numberOfPermutations = numberOfPermutations;
    }

    public boolean isTripleFormat() {
        return tripleFormat;
    }

    public void setTripleFormat(boolean tripleFormat) {
        this.tripleFormat = tripleFormat;
    }

    public String getMethod() {
        return method;
    }

    public void setMethod(String method) {
        this.method = method;
    }

    public int getNumberOfBins() {
        return numberOfBins;
    }

    public void setNumberOfBins(int numberOfBins) {
        this.numberOfBins = numberOfBins;
    }

    public int getNumberOfThreads() {
        return numberOfThreads;
    }

    public void setNumberOfThreads(int numberOfThreads) {
        this.numberOfThreads = numberOfThreads;
    }

    public boolean isHeader() {
        return header;
    }

    public void setHeader(boolean header) {
        this.header = header;
    }

    public double getpValueCutoff() {
        return pValueCutoff;
    }

    public void setpValueCutoff(double pValueCutoff) {
        this.pValueCutoff = pValueCutoff;
    }

    public boolean isRestricted() {
        return restricted;
    }

    public void setRestricted(boolean restricted) {
        this.restricted = restricted;
    }

    public List<Triplet> getTriplets() {
        return this.triplets;
    }

    public List<Triplet> getOmittedTriplets() {
        return omittedTriplets;
    }

    public void setSeed(long seed){
        this.seed = seed;
    }

    public CompleteRun(File fileGenesMiRNA, File fileGeneExpr, File filemiRExpr, File outputFile){
        this(fileGenesMiRNA, fileGeneExpr, filemiRExpr, outputFile, new SettingsManager());
    }

    public HashSet<String> getSelectedGenes() {
        return this.selectedGenes;
    }

    public void filterForGene(String selectedGene) {
        this.selectedGenes = new HashSet<>();
        this.selectedGenes.add(selectedGene);
    }

    /**
     * Reads the files and performs all CMI computations.
     */
    public void runComputation() throws IOException, ExecutionException, InterruptedException {

        if(this.completed){
            logger.error("Computation on this object was previously finished.");
        }

        long timeStart = System.currentTimeMillis();

        InteractionData interactions = new InteractionData();

        if(tripleFormat){
            logger.info("Reading CMI candidate file in triplet format.");

            interactions.readFileWithTriples(this.fileGenesMiRNA, selectedGenes);
        }
        else{
            logger.info("Reading CMI candidate file in set format.");

            interactions.readFileInSetFormat(this.fileGenesMiRNA, selectedGenes, restricted);
        }

        logger.info("" + interactions.getTriplets().size() + " interactions (triplets) selected for processing.");

        if(interactions.getTriplets().size() == 0){
            logger.info("Exit");
            System.exit(0);
        }

        //read only gene and miRNA expression data we actually need
        ArrayList<String> geneNames=new ArrayList<>(interactions.getGenes());
        ArrayList<String> miRNANames=new ArrayList<>(interactions.getMiRNAs());

        miRExpr=new ExpressionData(miRNANames);
        geneExpr=new ExpressionData(geneNames);

        logger.info("Reading gene expression data from " + fileGeneExpr);
        geneExpr.readFile(fileGeneExpr, header);

        logger.info("Reading miRNA expression data from " + filemiRExpr);
        miRExpr.readFile(filemiRExpr, header);

        if(geneExpr.getNumberOfSamples() != miRExpr.getNumberOfSamples())
            throw new IOException("Gene and miRNA expression files have differing sample numbers.");

        // Filter triplets based on correlations
        List<Triplet> originalTriplets = new ArrayList<>(interactions.getTriplets());
        interactions.getTriplets().clear();
        for(Triplet t : originalTriplets) {
            String g1 = t.getGeneOne();
            String g2 = t.getGeneTwo();
            String mir = t.getMiRNA();
            Integer g1Idx = geneExpr.getNameToData().get(g1);
            Integer g2Idx = geneExpr.getNameToData().get(g2);
            Integer mirIdx = miRExpr.getNameToData().get(mir);
            if(g1Idx == null || g2Idx == null || mirIdx == null) {
                interactions.getTriplets().add(t); // keep for later invalid marking
                continue;
            }
            List<Double> g1Expr = geneExpr.getExpressionData().get(g1Idx);
            List<Double> g2Expr = geneExpr.getExpressionData().get(g2Idx);
            List<Double> mirExpr = miRExpr.getExpressionData().get(mirIdx);
            double corrG1G2 = computeCorrelation(g1Expr, g2Expr);
            double corrMirG1 = computeCorrelation(mirExpr, g1Expr);
            double corrMirG2 = computeCorrelation(mirExpr, g2Expr);
            boolean keep = false;
            if(corrG1G2 > 0 && corrMirG1 < 0 && corrMirG2 < 0) keep = true;
            // if(corrG1G2 < 0 && corrMirG1 > 0 && corrMirG2 > 0) keep = true;
            if(keep) interactions.getTriplets().add(t);
        }
        logger.info("After correlation filtering: " + interactions.getTriplets().size() + " triplets remaining.");

        initialCube = IterativePartitioning.getInitialCube(geneExpr.getNumberOfSamples());

        Map<Boolean, List<Triplet>> indexedTriplets = interactions.getTriplets().stream().map(t -> {
            String gene1Name = t.getGeneOne();
            String gene2Name = t.getGeneTwo();
            String miRNAName = t.getMiRNA();

            Integer gene1Index = geneExpr.getNameToData().get(gene1Name);
            Integer gene2Index = geneExpr.getNameToData().get(gene2Name);
            Integer miRNAIndex = miRExpr.getNameToData().get(miRNAName);

            if(gene1Index == null){
                nonRepetitiveLogger.warn("Gene " + gene1Name + " not found in gene expression data");
                t.markInvalid();
                return t;
            }
            if(gene2Index == null){
                nonRepetitiveLogger.warn("Gene " + gene2Name + " not found in gene expression data");
                t.markInvalid();
                return t;
            }
            if(miRNAIndex == null){
                nonRepetitiveLogger.warn("miRNA " + miRNAName + " not found in miRNA expression data");
                t.markInvalid();
                return t;
            }

            t.setGeneOneIndex(gene1Index);
            t.setGeneTwoIndex(gene2Index);
            t.setMiRNAIndex(miRNAIndex);
            return(t);

        }).collect(Collectors.partitioningBy(Triplet.check()));

        this.triplets = indexedTriplets.get(true);
        this.omittedTriplets = indexedTriplets.get(false);

        logger.info("" + interactions.getTriplets().size() + " interactions (triplets) mapped to expression data.");

        if(this.method == "cupid") CMIComplete.initRandomized(geneExpr.getNumberOfSamples(), numberOfPermutations);

        // Group by pair and apply early stopping for Plan 2
        Map<String, List<Triplet>> tripletsByPair = this.triplets.stream().collect(Collectors.groupingBy(t -> t.getGeneOne() + "_" + t.getGeneTwo()));
        List<List<Double>> immutableGeneExpression = Collections.unmodifiableList(geneExpr.getExpressionData());
        List<List<Double>> immutableMiRNAExpression = Collections.unmodifiableList(miRExpr.getExpressionData());
        this.triplets = tripletsByPair.values().stream()
            .map(pair -> processPair(pair, immutableGeneExpression, immutableMiRNAExpression))
            .flatMap(List::stream)
            .collect(Collectors.toList());

        logger.info("After early stopping per pair: " + this.triplets.size() + " triplets remaining.");

        // Apply Benjamini-Hochberg correction
        this.triplets = BenjaminiHochberg.adjustPValues(this.triplets);

        this.completed = true;

        long end = System.currentTimeMillis();
        logger.info("Computation finished in " + (end - timeStart)/1000 + "s");

        logger.info("Saving results to " + outputFile);
        saveResults(this.triplets);
    }

    private void saveResults(List<Triplet> triplets) {
        logger.debug("Writing triplets to output file");
        FileWriter fw;
        try {
            fw = new FileWriter(outputFile);
            bw = new BufferedWriter(fw);
            bw.write("Source");
            bw.write(separator);
            bw.write("Target");
            bw.write(separator);
            bw.write("miRNA");
            bw.write(separator);
            bw.write("CMI");
            bw.write(separator);
            bw.write("p-value");
            bw.write(separator);
            bw.write("p-adjusted\n");

            for(Triplet t : triplets){
                if(t.getpAdjust() <= this.pValueCutoff) {
                    bw.write(t.getGeneOne() + separator + t.getGeneTwo() + separator + t.getMiRNA() + separator);
                    bw.write(t.getCmi() + separator + t.getpValue() + separator + t.getpAdjust() + "\n");
                    this.tripletsWrittenToDisk++;
                }
            }

            bw.flush();
            bw.close();
        } catch (IOException e) {
            e.printStackTrace();
        }

        String parent = "";
        if(outputFile.getParent() != null) parent = outputFile.getParent() + "/";
        String fileName = outputFile.getName();
        String extension = "";
        int pos = fileName.lastIndexOf(".");
        if (pos > 0) {
            extension = fileName.substring(pos, fileName.length());
            fileName = fileName.substring(0, pos);
        }
        File aggregatedFile = new File(parent + fileName + "_aggregated" + extension);
        logger.info("Writing aggregated gene pairs to file " + aggregatedFile.getName());

        try {

            fw = new FileWriter(aggregatedFile);
            bw = new BufferedWriter(fw);
            bw.write("Source");
            bw.write(separator);
            bw.write("Target");
            bw.write(separator);
            bw.write("Number of miRNAs");
            bw.write(separator);
            bw.write("miRNAs");
            bw.write(separator);
            bw.write("Number of significant miRNAs");
            bw.write(separator);
            bw.write("significant miRNAs");
            bw.write(separator);
            bw.write("CMI min");
            bw.write(separator);
            bw.write("CMI max");
            bw.write(separator);
            bw.write("p-value min");
            bw.write(separator);
            bw.write("p-value min");
            bw.write(separator);
            bw.write("p-adjusted min");
            bw.write(separator);
            bw.write("p-adjusted max");
            bw.write(separator);
            bw.write("p-adjusted Fisher\n");

            triplets.stream()
                    .collect(Collectors.groupingBy(Triplet::getGeneOne,
                            Collectors.groupingBy(Triplet::getGeneTwo,
                                    Collectors.toList())))
                    .forEach((geneOne, stringListMap) -> stringListMap
                            .forEach((geneTwo, listOfTriplets) -> {
                                try {
                                    double pFisher = FisherMethod.combinedPValue(
                                            listOfTriplets.stream()
                                                    .map(t -> t.getpAdjust())
                                                    .collect(Collectors.toList()));

                                    bw.write(geneOne);
                                    bw.write(separator);
                                    bw.write(geneTwo);
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.size()));
                                    bw.write(separator);
                                    bw.write(listOfTriplets.stream()
                                            .map(t -> t.getMiRNA())
                                            .collect(Collectors.joining(","))
                                    );
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets
                                            .stream()
                                            .filter(t -> t.getpAdjust() < pValueCutoff)
                                            .count()));
                                    bw.write(separator);
                                    bw.write(listOfTriplets
                                            .stream()
                                            .filter(t -> t.getpAdjust() < pValueCutoff)
                                            .map(t -> t.getMiRNA())
                                            .collect(Collectors.joining(","))
                                    );
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getCmi())
                                            .min().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getCmi())
                                            .max().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getpValue())
                                            .min().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getpValue())
                                            .max().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getpAdjust())
                                            .min().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(listOfTriplets.stream()
                                            .mapToDouble(t -> t.getpAdjust())
                                            .max().getAsDouble()));
                                    bw.write(separator);
                                    bw.write(String.valueOf(pFisher) + "\n");
                                } catch (IOException e) {
                                    e.printStackTrace();
                                }
                            }));
            bw.flush();
            bw.close();
        } catch (IOException e) {
            e.printStackTrace();
        }
    }


    /**
     * Computes CMI of genes and miRNA. Both (gene1,miRNA|gene2) and (gene2,miRNA|gene1) are computed and written into
     * the output file.
     * @param t The triplet for which we want to compute the CMI
     */
    public Triplet computeCMI(Triplet t, List<List<Double>> geneExpr, List<List<Double>> miRExpr) {

        List<Double> gene1Data = geneExpr.get(t.getGeneOneIndex());
        List<Double> gene2Data = geneExpr.get(t.getGeneTwoIndex());
        List<Double> miRNAData = miRExpr.get(t.getMiRNAIndex());

        double[] result = computeTriple(gene1Data, gene2Data, miRNAData);

        t.setCmi(result[0]);
        t.setpValue(result[1]);

        return(t);
    }

    /**
     * Run computation of CMI (geneInterData,miRNAData|geneCondData).
     * @param geneCondData expression data
     * @param geneInterData expression data
     * @param miRNAData expression data
     * @return First element is CMI, second is p-value;
     */
    private double[] computeTriple(List<Double> geneCondData, List<Double> geneInterData, List<Double> miRNAData) {  //gene1Data is randomized
        ArrayList<List<Double>> data = new ArrayList<>();
        double[] result=new double[2];
        data.add(geneInterData);
        data.add(miRNAData);
        data.add(geneCondData);  //this is randomized
        CMIComplete cmiComplete;

        cmiComplete = new CMIComplete(numberOfPermutations, data, this.considerZeros, this.seed);

        switch(method){
            case "cupid": cmiComplete.computeAsCUPID();
                break;
            case "uniform": cmiComplete.computeUniformGrid(this.numberOfBins);
                break;
            case "pseudouniform": cmiComplete.computePseudoUniformGrid(this.numberOfBins);
                break;
            default: cmiComplete.computeIterativePartitioning(initialCube, pChiSquare);
        }
        result[0]=cmiComplete.cmi;
        result[1]=cmiComplete.pValue;
        return result;

    }

    private double computeCorrelation(List<Double> x, List<Double> y) {
        double sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0, sumY2 = 0;
        int n = x.size();
        for(int i = 0; i < n; i++) {
            double xi = x.get(i);
            double yi = y.get(i);
            sumX += xi;
            sumY += yi;
            sumXY += xi * yi;
            sumX2 += xi * xi;
            sumY2 += yi * yi;
        }
        double numerator = n * sumXY - sumX * sumY;
        double denominator = Math.sqrt((n * sumX2 - sumX * sumX) * (n * sumY2 - sumY * sumY));
        if(denominator == 0) return 0;
        return numerator / denominator;
    }

    private List<Triplet> processPair(List<Triplet> pair, List<List<Double>> geneExpr, List<List<Double>> mirExpr) {
        List<Triplet> results = new ArrayList<>();
        for(Triplet t : pair) {
            Triplet computed = computeCMI(t, geneExpr, mirExpr);
            results.add(computed);
            // Early stopping: if p-value < 0.1, assume significant and stop checking other miRNAs for this pair
            if(computed.getpValue() < 0.1) break;
        }
        return results;
    }

}
