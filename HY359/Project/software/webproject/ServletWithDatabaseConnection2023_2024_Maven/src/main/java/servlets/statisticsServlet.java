package servlets;

import com.google.gson.Gson;
import database.tables.EditBookingsTable;
import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.PrintWriter;
import java.sql.SQLException;
import java.util.HashMap;
import java.util.Map;

public class statisticsServlet extends HttpServlet {
        @Override
        protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
            response.setContentType("application/json");
            response.setCharacterEncoding("UTF-8");

            // Example of what the data structure might look like
            EditPetOwnersTable ownersTable=new EditPetOwnersTable();
            EditPetKeepersTable keepersTable = new EditPetKeepersTable();
            EditBookingsTable bookingsTable = new EditBookingsTable();
            Map<String, Object> statistics = new HashMap<>();
            try {
                statistics.put("numCats", ownersTable.countCats()/* Fetch number of cats */);
                statistics.put("numDogs", ownersTable.countDogs()/* Fetch number of dogs */);
                statistics.put("moneyEarnedByKeepers", bookingsTable.calculateEarnings()[0]/* Calculate money earned by keepers */);
                statistics.put("moneyEarnedByApp", bookingsTable.calculateEarnings()[1]/* Calculate money earned by the application */);
                statistics.put("numPetKeepers", keepersTable.countPetKeepers()/* Fetch number of pet keepers */);
                statistics.put("numPetOwners", ownersTable.countPetOwners()/* Fetch number of pet owners */);
            } catch (SQLException | ClassNotFoundException e) {
                throw new RuntimeException(e);
            }

            String json = new Gson().toJson(statistics);
            try {
                System.out.println(bookingsTable.calculateEarnings()[0]);
                System.out.println(bookingsTable.calculateEarnings()[1]);
            } catch (SQLException | ClassNotFoundException e) {
                throw new RuntimeException(e);
            }
            response.getWriter().write(json);
        }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }
}