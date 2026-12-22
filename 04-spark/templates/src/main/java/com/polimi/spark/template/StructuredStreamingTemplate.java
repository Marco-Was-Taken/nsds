package com.polimi.spark.template;

import org.apache.spark.api.java.function.FlatMapFunction;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Encoders;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQuery;
import org.apache.spark.sql.streaming.StreamingQueryException;
import org.apache.spark.sql.streaming.Trigger;

import java.util.Arrays;
import java.util.concurrent.TimeoutException;

import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.expr;

/**
 * Lecture 3 (spark_03_stream.pdf, slides 18-27) — Structured Streaming Template.
 *
 * <p>Demonstrates the Unbounded Table programming model:
 * <ul>
 *   <li>Stream treated as a continuously appended DataFrame ({@code spark.readStream()}).</li>
 *   <li>Same batch-like SQL/DataFrame/Dataset API with incremental execution under the hood.</li>
 *   <li>Output modes: {@code complete} (entire result table), {@code update} (only changed rows),
 *       {@code append} (only new finalized rows — valid without aggregation or with event-time watermark).</li>
 * </ul>
 *
 * <p>Usage:
 * <ul>
 *   <li>Self-contained demo (default): {@code rate update} (uses built-in rate source, no netcat needed)</li>
 *   <li>Socket word count (slides 24-25): {@code socket complete localhost 9999} (start {@code wsl nc -lk 9999} first)</li>
 * </ul>
 */
public class StructuredStreamingTemplate {

    public static void main(String[] args) throws TimeoutException, StreamingQueryException {
        final String source = args.length > 0 ? args[0].toLowerCase() : "rate";
        final String outputMode = args.length > 1 ? args[1].toLowerCase() : "update";
        final String socketHost = args.length > 2 ? args[2] : "localhost";
        final int socketPort = args.length > 3 ? Integer.parseInt(args[3]) : 9999;

        SparkSession spark = SparkSession.builder()
                .master("local[4]")
                .appName("StructuredStreamingWordCount")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        Dataset<Row> wordCounts;

        if ("socket".equals(source)) {
            // Exact word count example from spark_03_stream.pdf (slides 24-25)
            Dataset<Row> lines = spark.readStream()
                    .format("socket")
                    .option("host", socketHost)
                    .option("port", socketPort)
                    .load();

            Dataset<String> words = lines
                    .as(Encoders.STRING())
                    .flatMap(
                            (FlatMapFunction<String, String>) line -> Arrays.asList(line.split("\\s+")).iterator(),
                            Encoders.STRING()
                    )
                    .filter((String w) -> !w.isEmpty());

            wordCounts = words.groupBy("value").count();
        } else {
            // Self-contained built-in rate source: generates (timestamp, value) rows every second
            Dataset<Row> rateStream = spark.readStream()
                    .format("rate")
                    .option("rowsPerSecond", 2)
                    .load();

            // Map generated integer values to 3 synthetic words ("cat", "dog", "owl")
            Dataset<Row> syntheticWords = rateStream.select(
                    expr("CASE WHEN value % 3 = 0 THEN 'cat' WHEN value % 3 = 1 THEN 'dog' ELSE 'owl' END").alias("word")
            );

            wordCounts = syntheticWords.groupBy(col("word")).count();
        }

        // Note: For an aggregation without a watermark, Spark allows "complete" or "update" (NOT "append").
        StreamingQuery query = wordCounts.writeStream()
                .outputMode(outputMode)
                .format("console")
                .option("truncate", "false")
                .trigger(Trigger.ProcessingTime("5 seconds"))
                .start();

        System.out.printf("Structured Streaming started [source=%s, outputMode=%s]. Press Ctrl+C to stop.%n",
                source, outputMode);
        query.awaitTermination();
    }
}
