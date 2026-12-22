package com.polimi.spark.template;

import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.api.java.JavaSparkContext;
import org.apache.spark.api.java.function.MapFunction;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Encoders;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.RowFactory;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.types.DataTypes;
import org.apache.spark.sql.types.StructType;
import scala.Tuple2;

import java.util.Arrays;

import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.sum;

/**
 * Lab 1 &amp; Eval 2022 Patterns — Iterative Computations &amp; Fixpoint Loops in Spark.
 *
 * <p>Demonstrates the three iterative Spark patterns that appear in Labs and Evaluation Exams:
 * <ol>
 *   <li><b>Iterative DataFrame Row Transform</b> ({@code Cities} Q3 / Eval 2022):
 *       {@code while (total < threshold)} using {@code df.map((MapFunction<Row, Row>) ..., Encoders.row(schema))},
 *       {@link RowFactory#create(Object...)}, {@code cache()}, {@code unpersist()}, and scalar extraction
 *       via {@code agg(sum(...)).first().getLong(0)}.</li>
 *   <li><b>Iterative Transitive Closure / Fixpoint</b> ({@code FriendsComputation} / Lab 1 Ex 2):
 *       {@code while (true)} self-join ({@code left.as("l").join(right.as("r"), ...)}),
 *       {@code union(...)}, {@code distinct()}, {@code cache()}, stopping when {@code newSize == size}.</li>
 *   <li><b>Iterative RDD Loop</b> ({@code InvestmentSimulator} / Tutorial):
 *       {@code while (sum < threshold)} transforming {@code JavaRDD<Tuple2<Double, Double>>} with
 *       {@code cache()} and {@code reduce(Double::sum)}.</li>
 * </ol>
 *
 * <p><b>Why {@code cache()} + {@code unpersist()} matters</b>: without caching inside an iterative loop,
 * Spark rebuilds an exponentially growing lineage DAG from scratch on every iteration!
 */
public class IterativeComputationTemplate {

    public static void main(String[] args) {
        final String mode = args.length > 0 ? args[0].toLowerCase() : "all";

        SparkSession spark = SparkSession.builder()
                .appName("IterativeComputationTemplate")
                .master("local[4]")
                .config("spark.driver.host", "127.0.0.1")
                .config("spark.driver.bindAddress", "127.0.0.1")
                .config("spark.sql.shuffle.partitions", "4")
                .getOrCreate();

        spark.sparkContext().setLogLevel("WARN");

        try {
            if ("all".equals(mode) || "dataframe".equals(mode)) {
                runIterativeDataFrame(spark);
            }
            if ("all".equals(mode) || "closure".equals(mode)) {
                runTransitiveClosure(spark);
            }
            if ("all".equals(mode) || "rdd".equals(mode)) {
                runIterativeRdd(spark);
            }
        } finally {
            spark.stop();
        }
    }

    /** Pattern 1 (Eval 2022 Cities Q3): transform DataFrame rows iteratively until an aggregate reaches a threshold. */
    private static void runIterativeDataFrame(SparkSession spark) {
        System.out.println("=== 1. Iterative DataFrame Row Transform (Cities Q3 pattern) ===");

        StructType schema = DataTypes.createStructType(Arrays.asList(
                DataTypes.createStructField("city", DataTypes.StringType, false),
                DataTypes.createStructField("population", DataTypes.IntegerType, false)
        ));

        Dataset<Row> population = spark.createDataFrame(Arrays.asList(
                RowFactory.create("Milan", 1350000),
                RowFactory.create("SmallVille", 800),
                RowFactory.create("Turin", 850000)
        ), schema).cache();

        final StructType rowSchema = population.schema();
        final long threshold = 2_300_000L;
        long totalPop = population.agg(sum(col("population"))).first().getLong(0);
        int year = 0;

        while (totalPop < threshold) {
            year++;
            System.out.printf("  Year %d: total population = %d%n", year, totalPop);

            Dataset<Row> next = population.map((MapFunction<Row, Row>) r -> {
                Object[] values = new Object[r.size()];
                for (int i = 0; i < r.size(); i++) {
                    values[i] = r.get(i);
                }
                int pop = r.getInt(1);
                values[1] = (int) Math.round(pop > 1000 ? pop * 1.02 : pop * 0.99);
                return RowFactory.create(values);
            }, Encoders.row(rowSchema)).cache();

            // Trigger action and release previous iteration's cached partitions
            long nextTotal = next.agg(sum(col("population"))).first().getLong(0);
            population.unpersist();
            population = next;
            totalPop = nextTotal;
        }

        System.out.printf("  Threshold reached at Year %d: total population = %d%n", year, totalPop);
        population.unpersist();
    }

    /** Pattern 2 (Lab 1 FriendsComputation): iterative self-join until fixpoint (newSize == size). */
    private static void runTransitiveClosure(SparkSession spark) {
        System.out.println("=== 2. Iterative Transitive Closure Fixpoint (FriendsComputation pattern) ===");

        StructType schema = DataTypes.createStructType(Arrays.asList(
                DataTypes.createStructField("person", DataTypes.StringType, false),
                DataTypes.createStructField("friend", DataTypes.StringType, false)
        ));

        Dataset<Row> step = spark.createDataFrame(Arrays.asList(
                RowFactory.create("Alice", "Bob"),
                RowFactory.create("Bob", "Charlie"),
                RowFactory.create("Charlie", "Diana")
        ), schema).cache();

        long size = step.count();
        int iteration = 0;

        while (true) {
            iteration++;
            Dataset<Row> left = step.as("l");
            Dataset<Row> right = step.as("r");

            Dataset<Row> newPairs = left
                    .join(right, col("l.friend").equalTo(col("r.person")))
                    .select(col("l.person").as("person"), col("r.friend").as("friend"));

            Dataset<Row> next = step.union(newPairs).distinct().cache();
            long newSize = next.count();

            step.unpersist();
            step = next;

            if (newSize == size) {
                System.out.printf("  Fixpoint reached after %d iterations (%d pairs):%n", iteration, newSize);
                break;
            }
            size = newSize;
        }

        step.orderBy("person", "friend").show();
        step.unpersist();
    }

    /** Pattern 3 (Tutorial InvestmentSimulator): iterative RDD loop with compound growth. */
    private static void runIterativeRdd(SparkSession spark) {
        System.out.println("=== 3. Iterative RDD Loop (InvestmentSimulator pattern) ===");

        JavaSparkContext jsc = JavaSparkContext.fromSparkContext(spark.sparkContext());
        JavaRDD<Tuple2<Double, Double>> investments = jsc.parallelize(Arrays.asList(
                new Tuple2<>(100.0, 0.05),
                new Tuple2<>(250.0, 0.08),
                new Tuple2<>(150.0, 0.10)
        )).cache();

        final double threshold = 700.0;
        int iteration = 0;
        double total = investments.map(Tuple2::_1).reduce(Double::sum);

        while (total < threshold) {
            iteration++;
            JavaRDD<Tuple2<Double, Double>> next = investments
                    .map(t -> new Tuple2<>(t._1() * (1.0 + t._2()), t._2()))
                    .cache();

            double nextTotal = next.map(Tuple2::_1).reduce(Double::sum);
            investments.unpersist();
            investments = next;
            total = nextTotal;
        }

        System.out.printf("  Final sum = %.2f after %d iterations%n", total, iteration);
        investments.unpersist();
    }
}
