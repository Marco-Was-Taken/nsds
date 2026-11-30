package com.polimi.nsds.spark.exam;

import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQueryException;

import static org.apache.spark.sql.functions.*;

/**
 * Starter entry point for the Apache Spark Evaluation Lab.
 *
 * <p>Run with Java 17 or Java 21 (recommended) via {@code .\spark\run-spark.ps1 -Module exam -MainClass ...}.
 */
public class SparkExamStarter {

    public static void main(String[] args) throws StreamingQueryException {
        final String master = args.length > 0 ? args[0] : "local[4]";

        SparkSession spark = SparkSession.builder()
                .master(master)
                .appName("NSDS Spark Exam")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("ERROR");

        try {
            System.out.println("SparkSession initialized successfully. Spark version: " + spark.version());
            // TODO: Implement batch (Spark SQL / RDD) or streaming (Structured Streaming) logic here
            // Remember:
            // 1. .cache() any DataFrame/RDD reused across multiple queries or iterative loops!
            // 2. For multiple streaming queries, end with: spark.streams().awaitAnyTermination();
        } finally {
            spark.stop();
        }
    }
}
