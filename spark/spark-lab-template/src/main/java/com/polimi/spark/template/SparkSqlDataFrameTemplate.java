package com.polimi.spark.template;

import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.api.java.JavaSparkContext;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.RowFactory;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.types.DataTypes;
import org.apache.spark.sql.types.StructField;
import org.apache.spark.sql.types.StructType;

import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import static org.apache.spark.sql.functions.avg;
import static org.apache.spark.sql.functions.coalesce;
import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.count;
import static org.apache.spark.sql.functions.countDistinct;
import static org.apache.spark.sql.functions.lit;
import static org.apache.spark.sql.functions.max;
import static org.apache.spark.sql.functions.max_by;
import static org.apache.spark.sql.functions.min;
import static org.apache.spark.sql.functions.sum;
import static org.apache.spark.sql.functions.when;

/**
 * Lecture 2 (spark_02_batch.pdf) + Lab 1/2 Patterns — Spark SQL &amp; DataFrame API Template.
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Building a {@link SparkSession} with {@code spark.driver.host=127.0.0.1} (safe for Windows hostnames with {@code _}).</li>
 *   <li>Reading CSV/JSON with explicit {@link StructType}, {@code inferSchema}, and custom {@code delimiter}.</li>
 *   <li>Caching reused DataFrames ({@code cache()} / {@code unpersist()}) to avoid unnecessary recomputations.</li>
 *   <li>Declarative operations: {@code filter}, {@code select}, {@code withColumn}, {@code when/otherwise}, {@code orderBy().limit(N)}.</li>
 *   <li>Joins: inner join and {@code left_outer} join with {@code coalesce(..., lit(0))} for missing keys (Bank Q3/Q4 pattern).</li>
 *   <li>Aggregations ({@code count}, {@code sum}, {@code avg}, {@code max_by}), extracting scalars ({@code first().getLong(0)}),
 *       SQL views ({@code spark.sql(...)}), programmatic DataFrame from RDD, and {@code explain(true)}.</li>
 * </ul>
 */
public class SparkSqlDataFrameTemplate {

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
        final String csvPath = args.length > 1 ? args[1] : resolveDataPath("employees.csv");
        final String jsonPath = args.length > 2 ? args[2] : resolveDataPath("employees.json");

        SparkSession spark = SparkSession.builder()
                .appName("SparkSqlDataFrameTemplate")
                .master(master)
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        try {
            // 1. Create a DataFrame from CSV with explicit programmatic schema (slide 11)
            List<StructField> fields = new ArrayList<>();
            fields.add(DataTypes.createStructField("name", DataTypes.StringType, false));
            fields.add(DataTypes.createStructField("age", DataTypes.IntegerType, true));
            fields.add(DataTypes.createStructField("department", DataTypes.StringType, true));
            fields.add(DataTypes.createStructField("salary", DataTypes.IntegerType, true));
            StructType schema = DataTypes.createStructType(fields);

            Dataset<Row> csvDf = spark.read()
                    .option("header", "true")
                    .schema(schema)
                    .csv(csvPath);

            System.out.println("=== 1. DataFrame read from CSV (explicit StructType schema) ===");
            csvDf.printSchema();
            csvDf.show();

            // 2. Create a DataFrame from JSON (or CSV with inferSchema=true & custom delimiter)
            Dataset<Row> employeeDf = spark.read().json(jsonPath);
            // Cache when the same DataFrame is reused across multiple queries/actions
            employeeDf.cache();

            // 3. DataFrame API operations (slide 13): declarative filter, column expression & when/otherwise
            // Note: in Java use col("salary").plus(10), .minus(), .multiply(), .gt(), .lt(), .equalTo()
            Dataset<Row> adultsWithBonus = employeeDf
                    .filter(col("age").gt(18))
                    .withColumn("band", when(col("salary").geq(120), lit("Senior")).otherwise(lit("Standard")))
                    .select(col("name"), col("department"), col("band"), col("salary").plus(10).alias("adjusted_salary"));

            System.out.println("=== 2. Adults (age > 18) with +10 salary bonus ===");
            adultsWithBonus.show();

            // 4. Aggregations (slide 15): count, countDistinct, avg, sum, min, max, max_by & Top-N
            Dataset<Row> deptStats = employeeDf
                    .groupBy(col("department"))
                    .agg(
                            count("*").alias("num_employees"),
                            countDistinct("name").alias("distinct_names"),
                            avg("salary").alias("avg_salary"),
                            sum("salary").alias("total_salary"),
                            min("salary").alias("min_salary"),
                            max("salary").alias("max_salary")
                    )
                    .orderBy(col("total_salary").desc());

            System.out.println("=== 3. Department salary statistics (sorted desc) ===");
            deptStats.show();

            // Top-N pattern (limit) & max_by / scalar extraction
            Dataset<Row> top2Depts = deptStats.limit(2);
            System.out.println("=== 3b. Top 2 departments by total salary ===");
            top2Depts.show();

            Dataset<Row> topEarner = employeeDf.agg(
                    max_by(col("name"), col("salary")).alias("top_earner"),
                    max("salary").alias("max_salary")
            );
            System.out.println("=== 3c. Highest earner (max_by) ===");
            topEarner.show();

            long totalPayroll = employeeDf.agg(sum("salary")).first().getLong(0);
            System.out.println("Total payroll scalar: " + totalPayroll);

            // 5. Joins + null-safe arithmetic (left_outer + coalesce(..., lit(0)))
            // Pattern used in Bank (deposits vs withdrawals) and Cities (population vs regions)
            Dataset<Row> bonuses = spark.createDataFrame(
                    Arrays.asList(
                            RowFactory.create("Engineering", 25),
                            RowFactory.create("Data", 15)
                    ),
                    DataTypes.createStructType(Arrays.asList(
                            DataTypes.createStructField("department", DataTypes.StringType, false),
                            DataTypes.createStructField("dept_bonus", DataTypes.IntegerType, false)
                    ))
            );
            Dataset<Row> deptWithBonus = deptStats
                    .join(bonuses, "department", "left_outer")
                    .withColumn("effective_bonus", coalesce(col("dept_bonus"), lit(0)))
                    .withColumn("total_with_bonus", col("total_salary").plus(col("effective_bonus")))
                    .orderBy(col("total_with_bonus").desc());

            System.out.println("=== 4. Left-outer join with null-safe coalesce ===");
            deptWithBonus.show();

            // 6. SQL API (slide 14): register temporary view and query with SQL string
            employeeDf.createOrReplaceTempView("employee");
            Dataset<Row> sqlResult = spark.sql(
                    "SELECT name, department, salary FROM employee WHERE salary < 100 ORDER BY salary DESC"
            );

            System.out.println("=== 5. SQL query (salary < 100) ===");
            sqlResult.show();

            // 7. Create a DataFrame programmatically from an RDD<Row> + StructType (slide 11)
            JavaSparkContext jsc = JavaSparkContext.fromSparkContext(spark.sparkContext());
            JavaRDD<Row> rowRdd = jsc.parallelize(Arrays.asList(
                    RowFactory.create("Grace", 31),
                    RowFactory.create("Henry", 27)
            ));
            StructType simpleSchema = DataTypes.createStructType(Arrays.asList(
                    DataTypes.createStructField("name", DataTypes.StringType, false),
                    DataTypes.createStructField("age", DataTypes.IntegerType, true)
            ));
            Dataset<Row> fromRddDf = spark.createDataFrame(rowRdd, simpleSchema);
            System.out.println("=== 6. DataFrame created from RDD + StructType ===");
            fromRddDf.show();

            // 8. Inspect Catalyst Logical Plan, Optimized Plan, and Physical Plan (slides 18-21)
            System.out.println("=== 7. Query Execution Plans (explain) ===");
            adultsWithBonus.explain(true);

            employeeDf.unpersist();
        } finally {
            spark.stop();
        }
    }
}
