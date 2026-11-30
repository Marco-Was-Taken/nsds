package it.polimi.nsds.spark.lab.cities;

import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.api.java.function.MapFunction;
import org.apache.spark.sql.Dataset;
import org.apache.spark.sql.Encoders;
import org.apache.spark.sql.Row;
import org.apache.spark.sql.RowFactory;
import org.apache.spark.sql.SparkSession;
import org.apache.spark.sql.streaming.StreamingQuery;
import org.apache.spark.sql.streaming.StreamingQueryException;
import org.apache.spark.sql.types.DataTypes;
import org.apache.spark.sql.types.StructField;
import org.apache.spark.sql.types.StructType;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.TimeoutException;

import static org.apache.spark.sql.functions.col;
import static org.apache.spark.sql.functions.max;
import static org.apache.spark.sql.functions.sum;
import static org.apache.spark.sql.functions.window;

public class Cities {
    private static final long POP_THRES = 100000000;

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


        final Dataset<Row> q1 = citiesPopulation.join(citiesRegions, "city")
                                                .groupBy(col("region"))
                                                .sum("population")
                                                .withColumnRenamed("sum(population)", "population");

        q1.show();
        final Dataset<Row> temp = citiesRegions.groupBy("region").count();

        final Dataset<Row> q2 = citiesPopulation.join(citiesRegions, "city")
                                                .groupBy(col("region"))
                                                .agg(max(col("population")))
                                                .join(temp, "region");

        q2.show();

        long totPop = q1.agg(sum(col("population"))).first().getLong(0);
        
        long year_count = 0;
        Dataset<Row> population = citiesPopulation;

        while(totPop < POP_THRES) {
            year_count++;
            
            System.out.println("Year: " + year_count + ", total population: " + totPop);
            population = population.map((MapFunction<Row, Row>) r -> {
                Object[] values = new Object[r.size()];
                for (int i = 0; i < r.size(); i++) {
                    values[i] = r.get(i);
                }

                if (r.getInt(2) > 1000) {
                    values[2] = (int) Math.round((int)values[2] * 1.01);
                } else {
                    values[2] = (int) Math.round((int)values[2] * 0.99);
                }

                return RowFactory.create(values);
            }, Encoders.row(population.schema()));

            population.cache();

            totPop = population.agg(sum(col("population")))
                               .first()
                               .getLong(0);
        }

        System.out.println("Year: " + year_count + ", total population: " + totPop);

        // JavaRDD where each element is an integer and represents the population of a city
        //JavaRDD<Integer> population = citiesPopulation.toJavaRDD().map(r -> r.getInt(2));

        // Bookings: the value represents the city of the booking
        final Dataset<Row> bookings = spark
                .readStream()
                .format("rate")
                .option("rowsPerSecond", 100)
                .load()
                .withColumn("value", col("value").mod(3500));

        final StreamingQuery q4 = citiesRegions.join(citiesPopulation, "city")
                                               .join(bookings, bookings.col("value").equalTo(citiesPopulation.col("id")))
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
