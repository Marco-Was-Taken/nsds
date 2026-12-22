package it.polimi.nsds.spark.lab.cities;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.TimeoutException;

import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQuery;
import org.apache.spark.sql.streaming.StreamingQueryException;
import org.apache.spark.sql.types.DataTypes;
import org.apache.spark.sql.types.StructField;
import org.apache.spark.sql.types.StructType;

import static org.apache.spark.sql.functions.*;

public class Cities {
    private static int threshold = 100000000;
    private static float increasedPercent = (float) 0.01;

    public static void main(String[] args) throws TimeoutException, IOException {
        final String master = args.length > 0 ? args[0] : "local[4]";
        final String filePath = args.length > 1 ? args[1] : "./";

        final SparkSession spark = SparkSession
                .builder()
                .master(master)
                .appName("SparkEval")
                .getOrCreate();
        spark.sparkContext().setLogLevel("ERROR");

        final List<StructField> citiesRegionsFields = new ArrayList<>();
        citiesRegionsFields.add(DataTypes.createStructField("city", DataTypes.StringType, false));
        citiesRegionsFields.add(DataTypes.createStructField("region", DataTypes.StringType, false));
        final StructType citiesRegionsSchema = DataTypes.createStructType(citiesRegionsFields);

        final List<StructField> citiesPopulationFields = new ArrayList<>();
        citiesPopulationFields.add(DataTypes.createStructField("id", DataTypes.IntegerType, false));
        citiesPopulationFields.add(DataTypes.createStructField("city", DataTypes.StringType, false));
        citiesPopulationFields.add(DataTypes.createStructField("population", DataTypes.IntegerType, false));
        final StructType citiesPopulationSchema = DataTypes.createStructType(citiesPopulationFields);

        final Dataset<Row> citiesPopulation = spark
                .read()
                .option("header", "true")
                .option("delimiter", ";")
                .schema(citiesPopulationSchema)
                .csv(filePath + "files/cities/cities_population.csv");

        final Dataset<Row> citiesRegions = spark
                .read()
                .option("header", "true")
                .option("delimiter", ";")
                .schema(citiesRegionsSchema)
                .csv(filePath + "files/cities/cities_regions.csv");

        final Dataset<Row> citiesPopulationRegions = citiesPopulation
                .join(citiesRegions, "city")
                .cache();

        final Dataset<Row> q1 =
                citiesPopulationRegions
                .groupBy("region")
                .sum("population").alias("TotalPopulation");

        q1.show();

        final Dataset<Row> q2 =
                citiesPopulationRegions
                        .groupBy("region")
                        .agg(
                                count(col("city")).alias("NumOfCities"),
                                max("population").alias("MostPopulatedCity")
                        );

        q2.show();

        // JavaRDD where each element is an integer and represents the population of a city
        JavaRDD<Integer> population = citiesPopulation.toJavaRDD().map(r -> r.getInt(2));

        int populationCount = population.reduce(Integer::sum);
        int year = 0;

        while(populationCount < threshold){
            year++;

            populationCount = population.reduce(Integer::sum);

            System.out.println("Year: " + year + " -> Population: " + populationCount);

            population = population
                            .map(x -> Math.round(x + increasedPercent * x))
                            .cache();

        }


        // Bookings: the value represents the city of the booking
        final Dataset<Row> bookings = spark
                .readStream()
                .format("rate")
                .option("rowsPerSecond", 100)
                .load()
                .withColumn("value", col("value").mod(3500));

        final StreamingQuery q4 =
                citiesPopulationRegions
                        .join(bookings, citiesPopulationRegions.col("id").equalTo(bookings.col("value")))
                        .groupBy(
                                col("region"),
                                window(col("timestamp"), "30 seconds", "5 seconds")
                        )
                        .count()
                        .writeStream()
                        .outputMode("update")
                        .format("console")
                        .start();

        try {
            q4.awaitTermination();
        } catch (final StreamingQueryException e) {
            e.printStackTrace();
        }

        spark.close();
    }
}