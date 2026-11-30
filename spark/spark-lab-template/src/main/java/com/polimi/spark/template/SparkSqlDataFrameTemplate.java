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
import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.count;
import static org.apache.spark.sql.functions.countDistinct;
import static org.apache.spark.sql.functions.max;
import static org.apache.spark.sql.functions.min;
import static org.apache.spark.sql.functions.sum;

/**
 * Lecture 2 (spark_02_batch.pdf) — Spark SQL & DataFrame API Template.
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Building a {@link SparkSession} (unified entry point for Spark SQL).</li>
 *   <li>Creating DataFrames ({@code Dataset<Row>}) from CSV/JSON files and programmatically from an RDD + {@link StructType}.</li>
 *   <li>Declarative DataFrame operations ({@code filter}, {@code select}, {@code groupBy}, built-in aggregations).</li>
 *   <li>Executing standard SQL queries via {@code createOrReplaceTempView} and {@code spark.sql(...)}.</li>
 *   <li>Inspecting Catalyst Logical &amp; Physical execution plans via {@code explain(true)}.</li>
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

            // 2. Create a DataFrame from JSON (schema inferred automatically)
            Dataset<Row> employeeDf = spark.read().json(jsonPath);

            // 3. DataFrame API operations (slide 13): declarative filter & column expression
            // Note: in Java use col("salary").plus(10) (operator '+' is Scala syntax)
            Dataset<Row> adultsWithBonus = employeeDf
                    .filter(col("age").gt(18))
                    .select(col("name"), col("department"), col("salary").plus(10).alias("adjusted_salary"));

            System.out.println("=== 2. Adults (age > 18) with +10 salary bonus ===");
            adultsWithBonus.show();

            // 4. Aggregations (slide 15): count, countDistinct, avg, sum, min, max
            Dataset<Row> deptStats = employeeDf
                    .groupBy(col("department"))
                    .agg(
                            count("*").alias("num_employees"),
                            countDistinct("name").alias("distinct_names"),
                            avg("salary").alias("avg_salary"),
                            sum("salary").alias("total_salary"),
                            min("salary").alias("min_salary"),
                            max("salary").alias("max_salary")
                    );

            System.out.println("=== 3. Department salary statistics ===");
            deptStats.show();

            // 5. SQL API (slide 14): register temporary view and query with SQL string
            employeeDf.createOrReplaceTempView("employee");
            Dataset<Row> sqlResult = spark.sql(
                    "SELECT name, department, salary FROM employee WHERE salary < 100 ORDER BY salary DESC"
            );

            System.out.println("=== 4. SQL query (salary < 100) ===");
            sqlResult.show();

            // 6. Create a DataFrame programmatically from an RDD<Row> + StructType (slide 11)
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
            System.out.println("=== 5. DataFrame created from RDD + StructType ===");
            fromRddDf.show();

            // 7. Inspect Catalyst Logical Plan, Optimized Plan, and Physical Plan (slides 18-21)
            System.out.println("=== 6. Query Execution Plans (explain) ===");
            adultsWithBonus.explain(true);
        } finally {
            spark.stop();
        }
    }
}
