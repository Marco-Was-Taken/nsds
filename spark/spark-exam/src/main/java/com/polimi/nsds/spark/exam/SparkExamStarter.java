package com.polimi.nsds.spark.exam;

import org.apache.spark.sql.SparkSession;

/**
 * Starter entry point for the Apache Spark Evaluation Lab.
 *
 * <p>Run with Java 17 or Java 21 (recommended) and JVM options:
 * {@code --add-opens=java.base/java.lang=ALL-UNNAMED --add-opens=java.base/java.nio=ALL-UNNAMED
 * --add-opens=java.base/sun.nio.ch=ALL-UNNAMED --add-opens=java.base/java.util=ALL-UNNAMED}
 */
public class SparkExamStarter {

    public static void main(String[] args) {
        final String master = args.length > 0 ? args[0] : "local[4]";

        SparkSession spark = SparkSession.builder()
                .master(master)
                .appName("NSDS Spark Exam")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        try {
            System.out.println("SparkSession initialized successfully. Spark version: " + spark.version());
            // TODO: Implement batch (Spark SQL / RDD) or streaming (Structured Streaming) logic here
        } finally {
            spark.stop();
        }
    }
}
