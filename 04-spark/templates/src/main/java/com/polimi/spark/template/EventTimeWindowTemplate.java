package com.polimi.spark.template;

import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQuery;
import org.apache.spark.sql.streaming.StreamingQueryException;
import org.apache.spark.sql.streaming.Trigger;

import java.util.concurrent.TimeoutException;

import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.count;
import static org.apache.spark.sql.functions.expr;
import static org.apache.spark.sql.functions.sum;
import static org.apache.spark.sql.functions.window;

/**
 * Lecture 3 (spark_03_stream.pdf, slides 28-36) — Event Time, Sliding Windows &amp; Late Data (Watermarking).
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Distinguishing <b>Event Time</b> (timestamp embedded in each record) from <b>Processing Time</b>.</li>
 *   <li>Windowed grouped aggregation over event time: e.g., 10-second windows sliding every 5 seconds
 *       computing both {@code count("*")} and {@code sum("quantity")}.</li>
 *   <li>Handling late data via <b>retraction</b> ({@code outputMode("update")} shows only changed rows since last evaluation)
 *       and bounding intermediate state using {@code withWatermark("eventTime", "15 seconds")} (required for {@code append}).</li>
 * </ul>
 *
 * <p>Self-contained: runs immediately with the built-in {@code rate} source (no external server required).
 * Pass {@code update} (default) or {@code append} as {@code args[0]} to compare output modes with watermarking.
 */
public class EventTimeWindowTemplate {

    public static void main(String[] args) throws TimeoutException, StreamingQueryException {
        final String outputMode = args.length > 0 ? args[0].toLowerCase() : "update";

        SparkSession spark = SparkSession.builder()
                .master("local[4]")
                .appName("EventTimeWindowTemplate")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        // Built-in rate source provides a 'timestamp' column (used as eventTime) and monotonic 'value'
        Dataset<Row> events = spark.readStream()
                .format("rate")
                .option("rowsPerSecond", 2)
                .load()
                .select(
                        col("timestamp").alias("eventTime"),
                        expr("CASE WHEN value % 3 = 0 THEN 'cat' WHEN value % 3 = 1 THEN 'dog' ELSE 'owl' END")
                                .alias("word"),
                        col("value").mod(5).plus(1).alias("quantity")
                );

        // 1. Define a watermark threshold (15 seconds):
        //    - Late events arriving within 15s of max(eventTime) still update old windows (retraction).
        //    - Events older than (maxEventTime - 15s) are discarded so Spark can garbage-collect old state.
        // 2. Group by a 10-second sliding event-time window advancing every 5 seconds, plus the word.
        Dataset<Row> windowedCounts = events
                .withWatermark("eventTime", "15 seconds")
                .groupBy(
                        window(col("eventTime"), "10 seconds", "5 seconds"),
                        col("word")
                )
                .agg(
                        count("*").alias("numEvents"),
                        sum("quantity").alias("totalQuantity")
                );

        StreamingQuery query = windowedCounts.writeStream()
                .outputMode(outputMode) // "update" shows live retractions; "append" emits each window once finalized past watermark
                .format("console")
                .option("truncate", "false")
                .trigger(Trigger.ProcessingTime("5 seconds"))
                .start();

        System.out.printf("Event-time windowed aggregation started [outputMode=%s]. Press Ctrl+C to stop.%n", outputMode);
        query.awaitTermination();
    }
}
