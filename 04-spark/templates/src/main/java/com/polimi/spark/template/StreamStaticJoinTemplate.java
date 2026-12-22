package com.polimi.spark.template;

import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQuery;
import org.apache.spark.sql.streaming.StreamingQueryException;
import org.apache.spark.sql.streaming.Trigger;
import org.apache.spark.sql.types.DataTypes;
import org.apache.spark.sql.types.StructType;

import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.concurrent.TimeoutException;

import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.lit;
import static org.apache.spark.sql.functions.sum;
import static org.apache.spark.sql.functions.when;
import static org.apache.spark.sql.functions.window;

/**
 * Lab 1 (EventEnrichment, Cities Q4) &amp; Eval 2025 (ProductAnalytics Q1–Q4) — Stream–Static Join
 * &amp; Multi-Query Structured Streaming Template.
 *
 * <p>Demonstrates the hybrid Batch + Streaming pattern tested in NSDS Spark Labs and Evaluation Exams:
 * <ol>
 *   <li><b>Batch + Cache</b>: compute static reference / Top-N results from CSV and call {@code .cache()}
 *       so Spark does not recompute static batch queries on every streaming micro-batch!</li>
 *   <li><b>Synthetic {@code rate} Stream</b>: generate test events with {@code timestamp}, mapped IDs
 *       via {@code when(...).otherwise(...)}, and quantities.</li>
 *   <li><b>Stream–Static Join + Windowing</b>: join the incoming stream with the cached static DataFrame
 *       and aggregate inside a sliding event-time window ({@code window(col("timestamp"), "15 seconds", "5 seconds")}).</li>
 *   <li><b>Output Mode {@code update}</b>: print only rows that changed since the last evaluation
 *       (explicitly required in Eval 2025).</li>
 *   <li><b>Multiple Concurrent Streaming Queries</b>: launch {@code q1} and {@code q2} and block with
 *       {@code spark.streams().awaitAnyTermination()} (never forget {@code awaitTermination()}, otherwise
 *       {@code spark.stop()} kills the stream immediately!).</li>
 * </ol>
 */
public class StreamStaticJoinTemplate {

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

    public static void main(String[] args) throws TimeoutException, StreamingQueryException {
        final String csvPath = args.length > 0 ? args[0] : resolveDataPath("employees.csv");

        SparkSession spark = SparkSession.builder()
                .master("local[4]")
                .appName("StreamStaticJoinTemplate")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        // 1. Static batch dataset (explicit schema + cache to avoid recomputation per micro-batch)
        StructType schema = DataTypes.createStructType(Arrays.asList(
                DataTypes.createStructField("name", DataTypes.StringType, false),
                DataTypes.createStructField("age", DataTypes.IntegerType, true),
                DataTypes.createStructField("department", DataTypes.StringType, true),
                DataTypes.createStructField("salary", DataTypes.IntegerType, true)
        ));

        Dataset<Row> employees = spark.read()
                .option("header", "true")
                .schema(schema)
                .csv(csvPath);

        // Example Q1-style static Top-N result, cached before joining with streams
        Dataset<Row> topEmployees = employees
                .orderBy(col("salary").desc())
                .limit(3)
                .select(col("name"), col("department"), col("salary").alias("baselineSalary"))
                .cache();

        System.out.println("=== Static Top-3 Employees (cached) ===");
        topEmployees.show();

        // 2. Streaming source using built-in 'rate' mapped via when(...).otherwise(...)
        Dataset<Row> activityStream = spark.readStream()
                .format("rate")
                .option("rowsPerSecond", 4)
                .load()
                .select(
                        col("timestamp"),
                        when(col("value").mod(4).equalTo(0), lit("Eve"))
                                .when(col("value").mod(4).equalTo(1), lit("Charlie"))
                                .when(col("value").mod(4).equalTo(2), lit("Alice"))
                                .otherwise(lit("Bob"))
                                .alias("name"),
                        col("value").mod(5).plus(1).alias("points")
                );

        // 3. Stream-Static Join + Sliding Window (size 15s, slide 5s)
        // Joining with 'topEmployees' filters the stream to top employees and enriches with department/baselineSalary.
        // Adding withWatermark allows bounded state and supports both 'update' and 'append' modes.
        Dataset<Row> windowedTopActivity = activityStream
                .withWatermark("timestamp", "30 seconds")
                .join(topEmployees, "name")
                .groupBy(
                        window(col("timestamp"), "15 seconds", "5 seconds"),
                        col("name"),
                        col("department")
                )
                .agg(sum("points").alias("streamPoints"));

        // 4. Second streaming query derived from the first (Eval 2025 Q4 pattern: compare stream vs static baseline)
        Dataset<Row> comparedWithBaseline = windowedTopActivity
                .join(topEmployees, new String[]{"name", "department"})
                .select(
                        col("window"),
                        col("name"),
                        col("baselineSalary"),
                        col("streamPoints"),
                        col("baselineSalary").minus(col("streamPoints")).alias("difference")
                );

        // outputMode("update") emits only rows whose result changed since the last trigger
        StreamingQuery qWindowed = windowedTopActivity.writeStream()
                .queryName("windowedTopActivity")
                .outputMode("update")
                .format("console")
                .option("truncate", "false")
                .trigger(Trigger.ProcessingTime("5 seconds"))
                .start();

        StreamingQuery qCompared = comparedWithBaseline.writeStream()
                .queryName("comparedWithBaseline")
                .outputMode("update")
                .format("console")
                .option("truncate", "false")
                .trigger(Trigger.ProcessingTime("5 seconds"))
                .start();

        System.out.println("Running 2 concurrent streaming queries [qWindowed, qCompared]. Press Ctrl+C to stop.");
        // Always wait on streams().awaitAnyTermination() when running multiple StreamingQueries!
        spark.streams().awaitAnyTermination();
    }
}
