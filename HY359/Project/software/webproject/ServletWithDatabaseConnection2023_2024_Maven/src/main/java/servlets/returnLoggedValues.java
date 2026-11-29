package servlets;

import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;
import mainClasses.PetKeeper;
import mainClasses.PetOwner;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.PrintWriter;
import java.sql.SQLException;

@WebServlet(name = "returnLoggedValues", value = "/returnLoggedValues")
public class returnLoggedValues extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session=request.getSession();
        response.setStatus(200);
        EditPetKeepersTable keepersTable = new EditPetKeepersTable();
        EditPetOwnersTable ownersTable = new EditPetOwnersTable();
        PetKeeper petkeeper=null;
        PetOwner petowner=null;
        try {
            petkeeper = keepersTable.getPetKeeperByUsername(session.getAttribute("loggedIn").toString());
            if(petkeeper!=null){
                System.out.println("User is a pet keeper!");
                response.getWriter().write(keepersTable.databasePetKeeperToJSON(petkeeper.getUsername(),petkeeper.getPassword()));
                return;
            }
            petowner=ownersTable.getPetOwnerByUsername((session.getAttribute("loggedIn").toString()));
            if(petowner!=null){
                System.out.println("User is a pet owner!");
                response.getWriter().write(ownersTable.databasePetOwnerToJSON(petowner.getUsername(),petowner.getPassword()));
                return;
            }
            System.out.println("Wtf?");

        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session = request.getSession();
        StringBuilder buffer = new StringBuilder();
        BufferedReader reader = request.getReader();
        String line;
        while ((line = reader.readLine()) != null) {
            buffer.append(line);
        }
        String data = buffer.toString();


        EditPetKeepersTable keepersTable = new EditPetKeepersTable();
        EditPetOwnersTable ownersTable = new EditPetOwnersTable();
        PetKeeper updatedKeeper;
        PetOwner updatedOwner;
        try {
            updatedKeeper = keepersTable.getPetKeeperByUsername(session.getAttribute("loggedIn").toString());
            updatedOwner = ownersTable.getPetOwnerByUsername(session.getAttribute("loggedIn").toString());
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }

        if (updatedKeeper != null) {
            updatedKeeper = keepersTable.jsonToPetKeeper(data);
            try {
                System.out.print("Updating Pet Keeper!");
                keepersTable.updatePetKeeper(updatedKeeper);
                response.setStatus(200);
            } catch (Exception e) {
                response.setStatus(403);
                e.printStackTrace();
            }
        }else if(updatedOwner!=null){
            updatedOwner = ownersTable.jsonToPetOwner(data);
            try {
                System.out.print("Updating Pet Owner!");
                ownersTable.updatePetOwner(updatedOwner);
                response.setStatus(200);
            } catch (Exception e) {
                response.setStatus(403);
                e.printStackTrace();
            }
        }
//        PetKeeper updatedUser = keepersTable.jsonToPetKeeper(data);


//        try {
//            keepersTable.updatePetKeeper(updatedUser);
//            response.setStatus(200);
//        } catch (Exception e) {
//            response.setStatus(403);
//            e.printStackTrace();
//        }
    }
}