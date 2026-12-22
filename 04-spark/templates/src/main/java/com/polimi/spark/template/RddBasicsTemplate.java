package com.polimi.spark.template;

import org.apache.spark.SparkConf;
import org.apache.spark.api.java.JavaPairRDD;
import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.api.java.JavaSparkContext;
import org.apache.spark.storage.StorageLevel;
import scala.Tuple2;

import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.List;

/**
 * Lecture 1 (spark_01_overview.pdf) — Apache Spark Core & RDD API Template.
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Initializing {@link SparkConf} and {@link JavaSparkContext} in local mode ({@code local[n]}).</li>
 *   <li>Creating RDDs via {@code sc.parallelize(...)} and {@code sc.textFile(...)}.</li>
 *   <li>Lazy transformations ({@code map}, {@code flatMap}, {@code filter}, {@code mapToPair}, {@code reduceByKey}).</li>
 *   <li>Actions ({@code reduce}, {@code count}, {@code collect}) that trigger DAG execution.</li>
 *   <li>Caching / persisting an RDD across multiple actions ({@code cache()}, {@code persist(StorageLevel)}).</li>
 * </ul>
 */
public class RddBasicsTemplate {

    private static String resolveDataPath(String fileName) {
        for (String candidate : Arrays.asList(
                "data/" + fileName,
                "spark-lab-template/data/" + fileName,
                "spark/spark-lab-template/data/" + fileName)) {
            Path p = Paths.get(candidate);
            if (Files.exists(p)) {
                return p.toAbsolutePath().toString();
            }
        }
        return "data/" + fileName;
    }

    public static void main(String[] args) {
        final String master = args.length > 0 ? args[0] : "local[4]";
        final String inputPath = args.length > 1 ? args[1] : resolveDataPath("words.txt");

        SparkConf conf = new SparkConf()
                .setAppName("RddBasicsTemplate")
                .setMaster(master)
                .set("spark.driver.host", "127.0.0.1")
                .set("spark.driver.bindAddress", "127.0.0.1");

        // Only one SparkContext can be active per JVM; always close it when done.
        try (JavaSparkContext sc = new JavaSparkContext(conf)) {
            sc.setLogLevel("WARN");

            // 1. RDD from a local Java collection
            List<String> localData = Arrays.asList("A", "B", "C", "D");
            JavaRDD<String> localRdd = sc.parallelize(localData);
            System.out.println("Local collection elements: " + localRdd.collect());

            // 2. RDD from external file (slide 25 example: sum of line lengths)
            JavaRDD<String> lines = sc.textFile(inputPath);

            // Persist in memory (or MEMORY_AND_DISK_SER) because 'lines' is reused by two actions below.
            // Without cache/persist, Spark would recompute 'lines' from disk for every action.
            lines.persist(StorageLevel.MEMORY_ONLY());

            // Transformation (lazy): transform each line into its length
            JavaRDD<Integer> lineLengths = lines.map(String::length);

            // Action: triggers a Spark job (DAG -> Stages -> Tasks) and returns result to driver
            int totalLength = lineLengths.reduce(Integer::sum);
            System.out.println("Total characters across all lines: " + totalLength);

            // 3. Classic Word Count (slides 5-7): Map -> Shuffle (reduceByKey) -> Reduce
            JavaPairRDD<String, Integer> wordCounts = lines
                    .flatMap(line -> Arrays.asList(line.split("\\s+")).iterator())
                    .filter(word -> !word.isEmpty())
                    .mapToPair(word -> new Tuple2<>(word, 1))
                    .reduceByKey(Integer::sum); // Triggers a shuffle boundary (new Stage)

            System.out.println("Word counts:");
            for (Tuple2<String, Integer> entry : wordCounts.collect()) {
                System.out.printf("  %-15s -> %d%n", entry._1(), entry._2());
            }

            // Release cached partitions when no longer needed
            lines.unpersist();
        }
    }
}
